#pragma once

// WCAG contrast, for the tests of colour tables: the demo themes and the workbench tokens.

#include <algorithm>
#include <cmath>

#include <imgui.h>

namespace dsb::testing {

/// WCAG 2.x relative luminance of an opaque packed colour.
[[nodiscard]] inline double Luminance(ImU32 color) {
  const auto linear = [color](unsigned shift) {
    const double c = static_cast<double>((color >> shift) & 0xFFU) / 255.0;
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
  };
  return (0.2126 * linear(IM_COL32_R_SHIFT)) + (0.7152 * linear(IM_COL32_G_SHIFT))
         + (0.0722 * linear(IM_COL32_B_SHIFT));
}

/// WCAG 2.x contrast ratio, 1 to 21.
[[nodiscard]] inline double Contrast(ImU32 a, ImU32 b) {
  const double first = Luminance(a);
  const double second = Luminance(b);
  return (std::max(first, second) + 0.05) / (std::min(first, second) + 0.05);
}

/// Body text (WCAG 1.4.3, AA).
inline constexpr double kTextContrast = 4.5;
/// Indicators, outlines and focus rings (WCAG 1.4.11).
inline constexpr double kGraphicContrast = 3.0;

}  // namespace dsb::testing
