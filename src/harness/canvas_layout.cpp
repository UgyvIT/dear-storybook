#include "canvas_layout.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "dsb/image/image.h"

namespace dsb::harness {
namespace {

int CanvasPixels(int logical, float scale) {
  const auto pixels = static_cast<int>(std::lround(static_cast<float>(logical) * scale));
  return std::clamp(pixels, 1, kMaxImageExtent);
}

std::string BackgroundZone(const SessionConfig& config, const Decorators& decorators) {
  if (!config.background.empty()) {
    return config.background;
  }
  if (!decorators.background.empty()) {
    return decorators.background;
  }
  return "surface";
}

}  // namespace

float ModeScale(const Mode& mode) noexcept {
  const int percent = std::clamp(mode.scale_percent, kMinScalePercent, kMaxScalePercent);
  return static_cast<float>(percent) / 100.0F;
}

CanvasLayout ResolveCanvasLayout(const SessionConfig& config, const Decorators& decorators) {
  const Mode& mode = config.mode;
  const float scale = ModeScale(mode);
  const bool auto_size = mode.viewport.IsAuto();
  const float padding = config.padding.value_or(decorators.padding.value_or(kDefaultPadding));
  CanvasLayout layout;
  layout.auto_size = auto_size;
  layout.width = CanvasPixels(auto_size ? config.max_canvas_width : mode.viewport.width, scale);
  layout.height = CanvasPixels(auto_size ? config.max_canvas_height : mode.viewport.height, scale);
  layout.scale = scale;
  layout.padding = std::round(std::max(padding, 0.0F) * scale);
  if (decorators.container_width && *decorators.container_width > 0.0F) {
    layout.container_width = std::round(*decorators.container_width * scale);
  }
  layout.background = BackgroundZone(config, decorators);
  return layout;
}

}  // namespace dsb::harness
