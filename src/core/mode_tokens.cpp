#include "mode_tokens.h"

#include <array>
#include <limits>
#include <utility>

#include "dsb/base/strings.h"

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

std::optional<int> ParsePositiveInt(std::string_view text) {
  const std::optional<long long> value = ParseInt(text);
  if (!value || *value <= 0 || *value > std::numeric_limits<int>::max()) {
    return std::nullopt;
  }
  return static_cast<int>(*value);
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
  switch (axis) {
    case ModeAxis::kTheme:
      return space.themes;
    case ModeAxis::kAccent:
      return space.accents;
    case ModeAxis::kDensity:
      return space.densities;
    case ModeAxis::kLocale:
      return space.locales;
    default:
      return {};
  }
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
  if (token.ends_with('%')) {
    token.remove_suffix(1);
  }
  return ParsePositiveInt(token);
}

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
  return Viewport{.width = *width, .height = *height, .preset = ""};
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

}  // namespace dsb::detail
