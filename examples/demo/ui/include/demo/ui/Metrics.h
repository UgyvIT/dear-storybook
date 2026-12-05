#pragma once

#include <array>
#include <cstddef>

#include "demo/ui/Size.h"

namespace demo::ui {

/// The measurements of a control of one Size. Lengths are pixels at the theme's scale; the font
/// size is unscaled, because Dear ImGui scales fonts itself (style.FontScaleMain, which
/// ApplyImGuiStyle sets).
struct ControlMetrics {
  float height = 0.0F;
  float paddingX = 0.0F;  ///< Between the border and the content.
  float gap = 0.0F;       ///< Between an icon and the label.
  float rounding = 0.0F;
  float fontSize = 0.0F;  ///< Unscaled.
};

/// The measurements of badges, in the same units as ControlMetrics.
struct BadgeMetrics {
  float height = 0.0F;
  float paddingX = 0.0F;
  float dotSize = 0.0F;   ///< The diameter of the status dot.
  float gap = 0.0F;       ///< Between the dot and the text.
  float fontSize = 0.0F;  ///< Unscaled.
};

/// Every size of a theme at its density and scale.
struct Metrics {
  float spacing = 0.0F;      ///< Between neighbouring components.
  float padding = 0.0F;      ///< Inside containers: windows, popups, tooltips.
  float borderWidth = 0.0F;  ///< Control outlines.
  std::array<ControlMetrics, kSizeCount> controls{};
  BadgeMetrics badge{};

  [[nodiscard]] const ControlMetrics& ForSize(Size size) const noexcept {
    return controls[static_cast<std::size_t>(size)];
  }
};

}  // namespace demo::ui
