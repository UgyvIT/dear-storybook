#include "DemoModes.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace demo::storybook {
namespace {

template <class Value>
struct Named {
  std::string_view name;
  Value value;
};

constexpr std::array<Named<ui::ColorScheme>, 3> kSchemes{{
    {.name = "dark", .value = ui::ColorScheme::Dark},
    {.name = "light", .value = ui::ColorScheme::Light},
    {.name = "high-contrast", .value = ui::ColorScheme::HighContrast},
}};

constexpr std::array<Named<ui::Accent>, 4> kAccents{{
    {.name = "default", .value = ui::Accent::Mono},
    {.name = "blue", .value = ui::Accent::Blue},
    {.name = "teal", .value = ui::Accent::Teal},
    {.name = "violet", .value = ui::Accent::Violet},
}};

constexpr std::array<Named<ui::Density>, 3> kDensities{{
    {.name = "compact", .value = ui::Density::Compact},
    {.name = "normal", .value = ui::Density::Normal},
    {.name = "spacious", .value = ui::Density::Spacious},
}};

template <class Value, std::size_t Count>
Value Lookup(const std::array<Named<Value>, Count>& table, std::string_view name, Value fallback) {
  const auto found = std::ranges::find(table, name, &Named<Value>::name);
  return found != table.end() ? found->value : fallback;
}

template <class Value, std::size_t Count>
std::vector<std::string> Names(const std::array<Named<Value>, Count>& table) {
  std::vector<std::string> names;
  names.reserve(Count);
  for (const Named<Value>& entry : table) {
    names.emplace_back(entry.name);
  }
  return names;
}

}  // namespace

dsb::ModeSpace DemoModeSpace() {
  dsb::ModeSpace space;
  space.themes = Names(kSchemes);
  space.accents = Names(kAccents);
  space.densities = Names(kDensities);
  space.locales = {"en"};
  return space;
}

ui::ThemeOptions ThemeOptionsFor(const dsb::Mode& mode) {
  constexpr float kPercent = 100.0F;
  return {.scheme = Lookup(kSchemes, mode.theme, ui::ColorScheme::Dark),
          .accent = Lookup(kAccents, mode.accent, ui::Accent::Mono),
          .density = Lookup(kDensities, mode.density, ui::Density::Normal),
          .scale = static_cast<float>(mode.scale_percent) / kPercent,
          .reducedMotion = mode.reduced_motion};
}

}  // namespace demo::storybook
