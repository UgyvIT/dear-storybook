#pragma once

#include <string_view>

#include <imgui.h>

#include "default_palette.h"

namespace dsb::harness {

/// Sets every colour of `style` from `palette`: neutral surfaces and controls, with the accent
/// reserved for state (checked, selected, focused, dragged) so the component, not the chrome,
/// draws the eye.
void ApplyPalette(const ThemePalette& palette, ImGuiStyle& style);

/// Sets the default theme's sizes on a 4 px grid (window padding 12, frame padding 8 x 5,
/// item spacing 8 x 6, radii 4 and 6, 1 px frame borders), with paddings and spacing
/// multiplied by `density` and rounded to whole pixels.
void ApplyMetrics(float density, ImGuiStyle& style);

/// 0.75 for "compact", 1.25 for "spacious", otherwise 1.
[[nodiscard]] float DensityFactor(std::string_view density) noexcept;

}  // namespace dsb::harness
