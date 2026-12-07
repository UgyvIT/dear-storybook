#include "mode_choices.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace dsb::app_ui {
namespace {

constexpr std::string_view kAutoViewport = "auto";

template <typename T, typename V>
std::optional<int> IndexOf(const std::vector<T>& values, const V& value) {
  const auto found = std::ranges::find(values, value);
  if (found == values.end()) {
    return std::nullopt;
  }
  return static_cast<int>(std::distance(values.begin(), found));
}

// Offers `names` with the mode's value selected: the one at `listed`, else `current` added
// after them. A scale or a viewport size of the mode's own so shows as it is, and every listed
// value stays a change.
void AddChoice(std::vector<ModeChoice>& choices, ModeAxis axis, std::string_view label,
               std::vector<std::string> names, std::optional<int> listed, std::string current) {
  if (!listed) {
    listed = static_cast<int>(names.size());
    names.push_back(std::move(current));
  }
  if (names.size() < 2) {
    return;  // nothing to pick
  }
  choices.push_back({.axis = axis, .label = label, .names = std::move(names), .selected = *listed});
}

std::string ScaleName(int scale) {
  return std::format("{}%", scale);
}

std::vector<std::string> ScaleNames(const ModeSpace& space) {
  std::vector<std::string> names;
  names.reserve(space.scales.size());
  for (const int scale : space.scales) {
    names.push_back(ScaleName(scale));
  }
  return names;
}

std::vector<std::string> ViewportNames(const ModeSpace& space) {
  std::vector<std::string> names{std::string(kAutoViewport)};
  for (const Viewport& preset : space.viewports) {
    names.push_back(preset.preset);
  }
  return names;
}

}  // namespace

std::vector<ModeChoice> ModeChoices(const ModeSpace& space, const Mode& mode) {
  std::vector<ModeChoice> choices;
  AddChoice(choices, ModeAxis::kTheme, "Theme", space.themes, IndexOf(space.themes, mode.theme),
            mode.theme);
  AddChoice(choices, ModeAxis::kAccent, "Accent", space.accents,
            IndexOf(space.accents, mode.accent), mode.accent);
  AddChoice(choices, ModeAxis::kDensity, "Density", space.densities,
            IndexOf(space.densities, mode.density), mode.density);
  AddChoice(choices, ModeAxis::kLocale, "Locale", space.locales,
            IndexOf(space.locales, mode.locale), mode.locale);
  AddChoice(choices, ModeAxis::kScale, "Scale", ScaleNames(space),
            IndexOf(space.scales, mode.scale_percent), ScaleName(mode.scale_percent));
  std::vector<std::string> viewports = ViewportNames(space);
  const std::optional<int> viewport =
      mode.viewport.IsAuto() ? std::optional<int>(0) : IndexOf(viewports, mode.viewport.preset);
  AddChoice(choices, ModeAxis::kViewport, "Viewport", std::move(viewports), viewport,
            mode.viewport.preset.empty()
                ? std::format("{}x{}", mode.viewport.width, mode.viewport.height)
                : mode.viewport.preset);
  return choices;
}

void PickModeValue(const ModeSpace& space, ModeAxis axis, int index, Mode& mode) {
  // The value at `at` of `values`; past them is the mode's own value, which it keeps.
  const auto pick = [](const auto& values, std::size_t at, auto& value) {
    if (at < values.size()) {
      value = values[at];
    }
  };
  const auto at = static_cast<std::size_t>(index);
  switch (axis) {
    case ModeAxis::kTheme:
      pick(space.themes, at, mode.theme);
      break;
    case ModeAxis::kAccent:
      pick(space.accents, at, mode.accent);
      break;
    case ModeAxis::kDensity:
      pick(space.densities, at, mode.density);
      break;
    case ModeAxis::kLocale:
      pick(space.locales, at, mode.locale);
      break;
    case ModeAxis::kScale:
      pick(space.scales, at, mode.scale_percent);
      break;
    case ModeAxis::kViewport:
      if (index == 0) {
        mode.viewport = Viewport{};  // "auto", before the presets
      } else {
        pick(space.viewports, at - 1, mode.viewport);
      }
      break;
  }
}

std::string_view ModeAxisId(ModeAxis axis) noexcept {
  switch (axis) {
    case ModeAxis::kTheme:
      return "theme";
    case ModeAxis::kAccent:
      return "accent";
    case ModeAxis::kDensity:
      return "density";
    case ModeAxis::kLocale:
      return "locale";
    case ModeAxis::kScale:
      return "scale";
    case ModeAxis::kViewport:
      return "viewport";
  }
  return "";
}

}  // namespace dsb::app_ui
