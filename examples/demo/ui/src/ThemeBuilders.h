#pragma once

#include "demo/ui/Theme.h"

namespace demo::ui::detail {

/// The colours of `scheme` with `accent`.
[[nodiscard]] Palette MakePalette(ColorScheme scheme, Accent accent) noexcept;

/// The sizes of `density` at `scale`, rounded to whole pixels. High contrast draws thicker
/// outlines.
[[nodiscard]] Metrics MakeMetrics(Density density, float scale, ColorScheme scheme) noexcept;

}  // namespace demo::ui::detail
