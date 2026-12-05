#include "demo/ui/Theme.h"

#include <algorithm>
#include <cmath>

#include "ThemeBuilders.h"

namespace demo::ui {
namespace {

constexpr float kMinScale = 0.25F;
constexpr float kMaxScale = 4.0F;

float ClampedScale(float scale) noexcept {
  return std::isfinite(scale) ? std::clamp(scale, kMinScale, kMaxScale) : 1.0F;
}

Theme& Current() {
  static Theme theme = MakeTheme();
  return theme;
}

}  // namespace

Theme MakeTheme(const ThemeOptions& options) {
  Theme theme;
  theme.options = options;
  theme.options.scale = ClampedScale(options.scale);
  theme.colors = detail::MakePalette(options.scheme, options.accent);
  theme.metrics = detail::MakeMetrics(options.density, theme.options.scale, options.scheme);
  return theme;
}

void SetTheme(const Theme& theme) {
  Current() = theme;
}

const Theme& CurrentTheme() {
  return Current();
}

}  // namespace demo::ui
