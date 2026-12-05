#include "dsb/core/mode_parser.h"

#include <array>
#include <format>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/base/suggest.h"

#include "mode_tokens.h"

namespace dsb {
namespace {

using detail::ModeAxis;

constexpr std::string_view kReducedMotion = "reduced-motion";
constexpr std::string_view kFullMotion = "motion";
constexpr std::array kWordAxes{ModeAxis::kTheme, ModeAxis::kDensity, ModeAxis::kAccent,
                               ModeAxis::kLocale};

Unexpected<Error> TokenError(std::string message, std::string_view token) {
  return MakeError(ErrorCode::kInvalidArgument, std::move(message), std::string(token));
}

/// Applies the tokens of one mode string to a base mode, one axis at most once.
class ModeParser {
 public:
  ModeParser(const ModeSpace& space, Mode base) : space_(&space), mode_(std::move(base)) {}

  Expected<Mode> Parse(std::string_view text) {
    for (const std::string_view part : Split(text, ',')) {
      const std::string_view token = Trim(part);
      if (token.empty()) {
        continue;
      }
      if (auto applied = ApplyToken(token); !applied) {
        return Unexpected(std::move(applied).error());
      }
    }
    if (auto valid = ValidateMode(mode_, *space_); !valid) {
      return Unexpected(std::move(valid).error());
    }
    return mode_;
  }

 private:
  Expected<void> ApplyToken(std::string_view token) {
    if (const std::size_t equals = token.find('='); equals != std::string_view::npos) {
      return ApplyKeyValue(Trim(token.substr(0, equals)), Trim(token.substr(equals + 1)), token);
    }
    if (EqualsIgnoreCaseAscii(token, kReducedMotion) || EqualsIgnoreCaseAscii(token, kFullMotion)) {
      return SetMotion(EqualsIgnoreCaseAscii(token, kReducedMotion), token);
    }
    if (const std::optional<int> scale = detail::ParseScaleToken(token)) {
      return SetScale(*scale, token);
    }
    if (std::optional<Viewport> viewport = detail::ParseViewportToken(token, *space_)) {
      return SetViewport(std::move(*viewport), token);
    }
    return ApplyWord(token);
  }

  Expected<void> ApplyKeyValue(std::string_view key, std::string_view value,
                               std::string_view token) {
    const std::optional<ModeAxis> axis = detail::ModeAxisFromKey(key);
    if (!axis) {
      return TokenError(std::format("Unknown mode axis '{}' in '{}' (axes: theme, accent, "
                                    "density, locale, scale, viewport, motion)",
                                    key, token),
                        token);
    }
    switch (*axis) {
      case ModeAxis::kScale:
        if (const std::optional<int> scale = detail::ParseScaleToken(value)) {
          return SetScale(*scale, token);
        }
        return TokenError(std::format("'{}' is not a scale; write e.g. scale=150", value), token);
      case ModeAxis::kViewport:
        if (std::optional<Viewport> viewport = detail::ParseViewportToken(value, *space_)) {
          return SetViewport(std::move(*viewport), token);
        }
        return TokenError(std::format("'{}' is not a viewport; write a preset ({}), auto or WxH",
                                      value, PresetNames()),
                          token);
      case ModeAxis::kMotion:
        if (EqualsIgnoreCaseAscii(value, "reduced") || EqualsIgnoreCaseAscii(value, "full")) {
          return SetMotion(EqualsIgnoreCaseAscii(value, "reduced"), token);
        }
        return TokenError(std::format("'{}' is not a motion setting; write motion=reduced or "
                                      "motion=full",
                                      value),
                          token);
      default:
        return ApplyName(*axis, value, token);
    }
  }

  Expected<void> ApplyName(ModeAxis axis, std::string_view value, std::string_view token) {
    const std::span<const std::string> names = detail::AxisNames(*space_, axis);
    if (std::optional<std::string> name = detail::FindName(names, value)) {
      return SetName(axis, std::move(*name), token);
    }
    std::vector<std::string_view> candidates(names.begin(), names.end());
    std::string message = std::format("Unknown {} '{}'", detail::ModeAxisName(axis), value);
    if (const std::optional<std::string_view> closest = SuggestClosest(value, candidates)) {
      message += std::format("; did you mean '{}'?", *closest);
    }
    return TokenError(message + std::format(" (valid: {})", Join(candidates, ", ")), token);
  }

  Expected<void> ApplyWord(std::string_view word) {
    std::vector<std::pair<ModeAxis, std::string>> matches;
    for (const ModeAxis axis : kWordAxes) {
      if (std::optional<std::string> name =
              detail::FindName(detail::AxisNames(*space_, axis), word)) {
        matches.emplace_back(axis, std::move(*name));
      }
    }
    if (matches.size() == 1) {
      return SetName(matches.front().first, std::move(matches.front().second), word);
    }
    if (matches.size() > 1) {
      const std::string_view first = detail::ModeAxisName(matches[0].first);
      const std::string_view second = detail::ModeAxisName(matches[1].first);
      return TokenError(std::format("'{}' could be the {} or the {}; write {}={} or {}={}", word,
                                    first, second, first, word, second, word),
                        word);
    }
    return UnknownWord(word);
  }

  [[nodiscard]] Unexpected<Error> UnknownWord(std::string_view word) const {
    std::vector<std::string_view> candidates{kReducedMotion, kFullMotion, kAutoViewportName};
    std::string valid;
    for (const ModeAxis axis : kWordAxes) {
      const std::span<const std::string> names = detail::AxisNames(*space_, axis);
      candidates.insert(candidates.end(), names.begin(), names.end());
      valid += std::format("{}s ({}), ", detail::ModeAxisName(axis), Join(names, ", "));
    }
    for (const Viewport& viewport : space_->viewports) {
      candidates.emplace_back(viewport.preset);
    }
    std::string message = std::format("Unknown mode token '{}'", word);
    if (const std::optional<std::string_view> closest = SuggestClosest(word, candidates)) {
      message += std::format("; did you mean '{}'?", *closest);
    }
    message += std::format(
        " Valid: {}a scale (150 or 150%), a viewport ({}, auto or WxH), "
        "reduced-motion or motion",
        valid, PresetNames());
    return TokenError(std::move(message), word);
  }

  [[nodiscard]] std::string PresetNames() const {
    std::vector<std::string_view> names;
    names.reserve(space_->viewports.size());
    for (const Viewport& viewport : space_->viewports) {
      names.emplace_back(viewport.preset);
    }
    return Join(names, ", ");
  }

  // One mode string describes one mode: an axis set twice is a mistake, not an override.
  Expected<void> Claim(ModeAxis axis, std::string_view token) {
    const auto [previous, inserted] = claimed_.try_emplace(axis, token);
    if (inserted) {
      return {};
    }
    return TokenError(std::format("'{}' sets the {} again (after '{}'); one mode string is one "
                                  "mode, use a mode matrix for several",
                                  token, detail::ModeAxisName(axis), previous->second),
                      token);
  }

  Expected<void> SetName(ModeAxis axis, std::string name, std::string_view token) {
    if (auto claimed = Claim(axis, token); !claimed) {
      return claimed;
    }
    switch (axis) {
      case ModeAxis::kTheme:
        mode_.theme = std::move(name);
        break;
      case ModeAxis::kAccent:
        mode_.accent = std::move(name);
        break;
      case ModeAxis::kDensity:
        mode_.density = std::move(name);
        break;
      default:
        mode_.locale = std::move(name);
        break;
    }
    return {};
  }

  Expected<void> SetScale(int scale, std::string_view token) {
    if (auto claimed = Claim(ModeAxis::kScale, token); !claimed) {
      return claimed;
    }
    mode_.scale_percent = scale;
    return {};
  }

  Expected<void> SetViewport(Viewport viewport, std::string_view token) {
    if (auto claimed = Claim(ModeAxis::kViewport, token); !claimed) {
      return claimed;
    }
    mode_.viewport = std::move(viewport);
    return {};
  }

  Expected<void> SetMotion(bool reduced, std::string_view token) {
    if (auto claimed = Claim(ModeAxis::kMotion, token); !claimed) {
      return claimed;
    }
    mode_.reduced_motion = reduced;
    return {};
  }

  const ModeSpace* space_;
  Mode mode_;
  std::map<ModeAxis, std::string> claimed_;  // axis -> the token that set it
};

}  // namespace

Expected<Mode> ParseMode(std::string_view text, const ModeSpace& space, const Mode& base) {
  return ModeParser(space, base).Parse(text);
}

}  // namespace dsb
