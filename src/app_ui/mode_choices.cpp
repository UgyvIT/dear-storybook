#include "mode_choices.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <iterator>
#include <utility>

namespace dsb::app_ui {
namespace {

constexpr std::string_view kAutoViewport = "auto";

template <typename T, typename V>
int IndexOf(const std::vector<T>& values, const V& value) {
  const auto found = std::ranges::find(values, value);
  return found == values.end() ? 0 : static_cast<int>(std::distance(values.begin(), found));
}

void AddChoice(std::vector<ModeChoice>& choices, ModeAxis axis, std::string_view label,
               std::vector<std::string> names, int selected) {
  if (names.size() < 2) {
    return;  // nothing to pick
  }
  choices.push_back(
      {.axis = axis, .label = label, .names = std::move(names), .selected = selected});
}

std::vector<std::string> ScaleNames(const ModeSpace& space) {
  std::vector<std::string> names;
  names.reserve(space.scales.size());
  for (const int scale : space.scales) {
    names.push_back(std::format("{}%", scale));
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
  AddChoice(choices, ModeAxis::kTheme, "Theme", space.themes, IndexOf(space.themes, mode.theme));
  AddChoice(choices, ModeAxis::kAccent, "Accent", space.accents,
            IndexOf(space.accents, mode.accent));
  AddChoice(choices, ModeAxis::kDensity, "Density", space.densities,
            IndexOf(space.densities, mode.density));
  AddChoice(choices, ModeAxis::kLocale, "Locale", space.locales,
            IndexOf(space.locales, mode.locale));
  AddChoice(choices, ModeAxis::kScale, "Scale", ScaleNames(space),
            IndexOf(space.scales, mode.scale_percent));
  std::vector<std::string> viewports = ViewportNames(space);
  const int viewport = mode.viewport.IsAuto() ? 0 : IndexOf(viewports, mode.viewport.preset);
  AddChoice(choices, ModeAxis::kViewport, "Viewport", std::move(viewports), viewport);
  return choices;
}

void PickModeValue(const ModeSpace& space, ModeAxis axis, int index, Mode& mode) {
  const auto at = static_cast<std::size_t>(index);
  switch (axis) {
    case ModeAxis::kTheme:
      mode.theme = space.themes.at(at);
      break;
    case ModeAxis::kAccent:
      mode.accent = space.accents.at(at);
      break;
    case ModeAxis::kDensity:
      mode.density = space.densities.at(at);
      break;
    case ModeAxis::kLocale:
      mode.locale = space.locales.at(at);
      break;
    case ModeAxis::kScale:
      mode.scale_percent = space.scales.at(at);
      break;
    case ModeAxis::kViewport:
      mode.viewport = index == 0 ? Viewport{} : space.viewports.at(at - 1);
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
