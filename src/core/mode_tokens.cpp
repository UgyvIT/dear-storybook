#include "mode_tokens.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/base/suggest.h"

namespace dsb::detail {
namespace {

constexpr std::array<std::pair<std::string_view, ModeAxis>, 7> kAxisNames{{
    {"theme", ModeAxis::kTheme},
    {"accent", ModeAxis::kAccent},
    {"density", ModeAxis::kDensity},
    {"locale", ModeAxis::kLocale},
    {"scale", ModeAxis::kScale},
    {"viewport", ModeAxis::kViewport},
    {"motion", ModeAxis::kMotion},
}};

bool IsDigits(std::string_view text) noexcept {
  return !text.empty() && std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; });
}

std::string_view WithoutPercent(std::string_view token) noexcept {
  if (token.ends_with('%')) {
    token.remove_suffix(1);
  }
  return token;
}

std::optional<int> ParsePositiveInt(std::string_view text) {
  const std::optional<long long> value = ParseInt(text);
  if (!value || *value <= 0 || *value > std::numeric_limits<int>::max()) {
    return std::nullopt;
  }
  return static_cast<int>(*value);
}

// "390x844" (or "390X844") -> a custom viewport. Positive numbers that fit an int only; no check
// of the viewport range.
std::optional<Viewport> ParseSizeToken(std::string_view token) {
  const std::size_t separator = token.find_first_of("xX");
  if (separator == std::string_view::npos) {
    return std::nullopt;
  }
  const std::optional<int> width = ParsePositiveInt(token.substr(0, separator));
  const std::optional<int> height = ParsePositiveInt(token.substr(separator + 1));
  if (!width || !height) {
    return std::nullopt;
  }
  return Viewport{.width = *width, .height = *height};
}

}  // namespace

std::string_view ModeAxisName(ModeAxis axis) noexcept {
  for (const auto& [name, value] : kAxisNames) {
    if (value == axis) {
      return name;
    }
  }
  return "axis";
}

std::optional<ModeAxis> ModeAxisFromKey(std::string_view key) noexcept {
  for (const auto& [name, value] : kAxisNames) {
    if (EqualsIgnoreCaseAscii(name, key)) {
      return value;
    }
  }
  return std::nullopt;
}

std::span<const std::string> AxisNames(const ModeSpace& space, ModeAxis axis) {
  // An axis the host lists nothing on does not vary: it holds Mode{}'s value.
  static const Mode kUnvaried;
  const auto names = [](const std::vector<std::string>& listed,
                        const std::string& unvaried) -> std::span<const std::string> {
    return listed.empty() ? std::span(&unvaried, 1) : std::span(listed);
  };
  switch (axis) {
    case ModeAxis::kTheme:
      return names(space.themes, kUnvaried.theme);
    case ModeAxis::kAccent:
      return names(space.accents, kUnvaried.accent);
    case ModeAxis::kDensity:
      return names(space.densities, kUnvaried.density);
    case ModeAxis::kLocale:
      return names(space.locales, kUnvaried.locale);
    default:
      return {};
  }
}

std::string UnknownNameMessage(std::string_view axis, std::string_view value,
                               std::span<const std::string> valid) {
  const std::vector<std::string_view> names(valid.begin(), valid.end());
  return std::format("Unknown {} '{}'{} (valid: {})", axis, value, DidYouMean(value, names),
                     Join(names, ", "));
}

std::optional<std::string> FindName(std::span<const std::string> names, std::string_view word) {
  for (const std::string& name : names) {
    if (EqualsIgnoreCaseAscii(name, word)) {
      return name;
    }
  }
  return std::nullopt;
}

std::optional<int> ParseScaleToken(std::string_view token) {
  return ParsePositiveInt(WithoutPercent(token));
}

std::optional<Viewport> ParseViewportToken(std::string_view token, const ModeSpace& space) {
  if (EqualsIgnoreCaseAscii(token, kAutoViewportName)) {
    return Viewport{};
  }
  if (const Viewport* preset = space.FindViewport(token)) {
    return *preset;
  }
  return ParseSizeToken(token);
}

bool IsScaleShaped(std::string_view token) noexcept {
  return IsDigits(WithoutPercent(token));
}

bool IsSizeShaped(std::string_view token) noexcept {
  const std::size_t separator = token.find_first_of("xX");
  return separator != std::string_view::npos && IsDigits(token.substr(0, separator))
         && IsDigits(token.substr(separator + 1));
}

std::string ScaleOutOfRange(std::string_view scale) {
  return std::format("Scale {}% is outside {}%..{}%", WithoutPercent(scale), kMinScalePercent,
                     kMaxScalePercent);
}

std::string ViewportOutOfRange(std::string_view size) {
  return std::format("Viewport {} is outside 1..{} pixels", size, kMaxViewportExtent);
}

}  // namespace dsb::detail
