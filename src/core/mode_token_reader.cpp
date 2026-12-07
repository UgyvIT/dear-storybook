#include <array>
#include <cstddef>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/base/suggest.h"

#include "mode_tokens.h"

namespace dsb::detail {
namespace {

// The axes whose values are names, with the plural their list goes under in error messages.
struct WordAxis {
  ModeAxis axis;
  std::string_view plural;
};
constexpr std::array<WordAxis, 4> kWordAxes{{
    {.axis = ModeAxis::kTheme, .plural = "themes"},
    {.axis = ModeAxis::kDensity, .plural = "densities"},
    {.axis = ModeAxis::kAccent, .plural = "accents"},
    {.axis = ModeAxis::kLocale, .plural = "locales"},
}};

Unexpected<Error> TokenError(std::string message, std::string_view token) {
  return MakeError(ErrorCode::kInvalidArgument, std::move(message), std::string(token));
}

// "a or b", "a, b or c": a choice between `options`, of which there are at least two.
std::string Choice(std::span<const std::string> options) {
  std::string text = options.front();
  for (std::size_t at = 1; at < options.size(); ++at) {
    text += at + 1 == options.size() ? " or " : ", ";
    text += options[at];
  }
  return text;
}

std::string PresetNames(const ModeSpace& space) {
  std::vector<std::string_view> names;
  names.reserve(space.viewports.size());
  for (const Viewport& viewport : space.viewports) {
    names.emplace_back(viewport.preset);
  }
  return Join(names, ", ");
}

/// Classifies the tokens of mode strings against one mode space.
class TokenReader {
 public:
  TokenReader(const ModeSpace& space, std::string_view token) : space_(&space), token_(token) {}

  Expected<ModeToken> Read() {
    if (const std::size_t equals = token_.find('='); equals != std::string_view::npos) {
      return ReadKeyValue(Trim(token_.substr(0, equals)), Trim(token_.substr(equals + 1)));
    }
    std::vector<ModeToken> readings = Readings();
    if (readings.size() == 1) {
      return std::move(readings.front());
    }
    if (readings.size() > 1) {
      return Ambiguous(readings);
    }
    // A number or a size that no parse took holds no value in range, such as 0 or 0x0.
    if (IsScaleShaped(token_)) {
      return TokenError(ScaleOutOfRange(token_), token_);
    }
    if (IsSizeShaped(token_)) {
      return TokenError(ViewportOutOfRange(token_), token_);
    }
    return UnknownWord();
  }

 private:
  [[nodiscard]] Unexpected<Error> Ambiguous(std::span<const ModeToken> readings) const {
    std::vector<std::string> axes;
    std::vector<std::string> tokens;
    for (const ModeToken& reading : readings) {
      axes.push_back(std::format("the {}", ModeAxisName(reading.axis)));
      tokens.push_back(ExplicitModeToken(reading));
    }
    return TokenError(
        std::format("'{}' could be {}; write {}", token_, Choice(axes), Choice(tokens)), token_);
  }

  Expected<ModeToken> ReadKeyValue(std::string_view key, std::string_view value) {
    const std::optional<ModeAxis> axis = ModeAxisFromKey(key);
    if (!axis) {
      return TokenError(std::format("Unknown mode axis '{}' in '{}' (axes: theme, accent, "
                                    "density, locale, scale, viewport, motion)",
                                    key, token_),
                        token_);
    }
    switch (*axis) {
      case ModeAxis::kScale:
        if (const std::optional<int> scale = ParseScaleToken(value)) {
          return Scale(*scale);
        }
        if (IsScaleShaped(value)) {
          return TokenError(ScaleOutOfRange(value), token_);
        }
        return TokenError(std::format("'{}' is not a scale; write e.g. scale=150", value), token_);
      case ModeAxis::kViewport:
        if (std::optional<Viewport> viewport = ParseViewportToken(value, *space_)) {
          return ViewportToken(std::move(*viewport));
        }
        if (IsSizeShaped(value)) {
          return TokenError(ViewportOutOfRange(value), token_);
        }
        return TokenError(std::format("'{}' is not a viewport; write a preset ({}), auto or WxH",
                                      value, PresetNames(*space_)),
                          token_);
      case ModeAxis::kMotion:
        if (EqualsIgnoreCaseAscii(value, "reduced") || EqualsIgnoreCaseAscii(value, "full")) {
          return Motion(EqualsIgnoreCaseAscii(value, "reduced"));
        }
        return TokenError(
            std::format("'{}' is not a motion setting; write motion=reduced or motion=full", value),
            token_);
      default:
        return ReadName(*axis, value);
    }
  }

  Expected<ModeToken> ReadName(ModeAxis axis, std::string_view value) {
    const std::span<const std::string> names = AxisNames(*space_, axis);
    if (std::optional<std::string> name = FindName(names, value)) {
      return Name(axis, std::move(*name));
    }
    return TokenError(UnknownNameMessage(ModeAxisName(axis), value, names), token_);
  }

  // Every value the bare token can be read as: motion, scale, viewport, then the named axes.
  [[nodiscard]] std::vector<ModeToken> Readings() const {
    std::vector<ModeToken> readings;
    if (EqualsIgnoreCaseAscii(token_, kReducedMotionWord)
        || EqualsIgnoreCaseAscii(token_, kFullMotionWord)) {
      readings.push_back(Motion(EqualsIgnoreCaseAscii(token_, kReducedMotionWord)));
    }
    if (const std::optional<int> scale = ParseScaleToken(token_)) {
      readings.push_back(Scale(*scale));
    }
    if (std::optional<Viewport> viewport = ParseViewportToken(token_, *space_)) {
      readings.push_back(ViewportToken(std::move(*viewport)));
    }
    for (const WordAxis& word : kWordAxes) {
      if (std::optional<std::string> name = FindName(AxisNames(*space_, word.axis), token_)) {
        readings.push_back(Name(word.axis, std::move(*name)));
      }
    }
    return readings;
  }

  [[nodiscard]] Unexpected<Error> UnknownWord() const {
    std::vector<std::string_view> candidates{kReducedMotionWord, kFullMotionWord,
                                             kAutoViewportName};
    std::string valid;
    for (const WordAxis& word : kWordAxes) {
      const std::span<const std::string> names = AxisNames(*space_, word.axis);
      candidates.insert(candidates.end(), names.begin(), names.end());
      valid += std::format("{} ({}), ", word.plural, Join(names, ", "));
    }
    for (const Viewport& viewport : space_->viewports) {
      candidates.emplace_back(viewport.preset);
    }
    std::string message = std::format("Unknown mode token '{}'", token_);
    const std::string hint = DidYouMean(token_, candidates);
    message += hint.empty() ? std::string(".") : hint;
    message += std::format(
        " Valid: {}a scale (150 or 150%), a viewport ({}, auto or WxH), "
        "reduced-motion or motion",
        valid, PresetNames(*space_));
    return TokenError(std::move(message), token_);
  }

  [[nodiscard]] ModeToken Base(ModeAxis axis) const {
    ModeToken token;
    token.axis = axis;
    token.text = std::string(token_);
    return token;
  }
  [[nodiscard]] ModeToken Name(ModeAxis axis, std::string name) const {
    ModeToken token = Base(axis);
    token.name = std::move(name);
    return token;
  }
  [[nodiscard]] ModeToken Scale(int scale) const {
    ModeToken token = Base(ModeAxis::kScale);
    token.scale_percent = scale;
    return token;
  }
  [[nodiscard]] ModeToken ViewportToken(Viewport viewport) const {
    ModeToken token = Base(ModeAxis::kViewport);
    token.viewport = std::move(viewport);
    return token;
  }
  [[nodiscard]] ModeToken Motion(bool reduced) const {
    ModeToken token = Base(ModeAxis::kMotion);
    token.reduced_motion = reduced;
    return token;
  }

  const ModeSpace* space_;
  std::string_view token_;
};

}  // namespace

bool ModeToken::operator==(const ModeToken& other) const {
  return axis == other.axis && name == other.name && scale_percent == other.scale_percent
         && viewport == other.viewport && reduced_motion == other.reduced_motion;
}

Expected<ModeToken> ReadModeToken(std::string_view token, const ModeSpace& space) {
  return TokenReader(space, token).Read();
}

std::string ExplicitModeToken(const ModeToken& token) {
  const std::string_view axis = ModeAxisName(token.axis);
  switch (token.axis) {
    case ModeAxis::kScale:
      return std::format("{}={}", axis, token.scale_percent);
    case ModeAxis::kViewport:
      if (!token.viewport.preset.empty()) {
        return std::format("{}={}", axis, token.viewport.preset);
      }
      if (token.viewport.IsAuto()) {
        return std::format("{}={}", axis, kAutoViewportName);
      }
      return std::format("{}={}x{}", axis, token.viewport.width, token.viewport.height);
    case ModeAxis::kMotion:
      return std::format("{}={}", axis, token.reduced_motion ? "reduced" : "full");
    default:
      return std::format("{}={}", axis, token.name);
  }
}

void ApplyModeToken(const ModeToken& token, Mode& mode) {
  switch (token.axis) {
    case ModeAxis::kTheme:
      mode.theme = token.name;
      break;
    case ModeAxis::kAccent:
      mode.accent = token.name;
      break;
    case ModeAxis::kDensity:
      mode.density = token.name;
      break;
    case ModeAxis::kLocale:
      mode.locale = token.name;
      break;
    case ModeAxis::kScale:
      mode.scale_percent = token.scale_percent;
      break;
    case ModeAxis::kViewport:
      mode.viewport = token.viewport;
      break;
    case ModeAxis::kMotion:
      mode.reduced_motion = token.reduced_motion;
      break;
  }
}

}  // namespace dsb::detail
