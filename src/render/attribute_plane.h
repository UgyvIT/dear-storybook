#pragma once

// Linear interpolation of a vertex attribute (a texture coordinate or a colour channel) over a
// triangle, as a plane equation anchored at the triangle's first vertex:
//
//     value(p) = (origin + step_x * dx) + step_y * dy,   (dx, dy) = p - anchor in subpixels
//
// The evaluation order is fixed and this library forbids contraction, so values are
// reproducible. Anchoring at the first vertex in index order matters for rectangles: ImGui
// emits them as triangles (a, b, c) and (a, c, d), and wherever an attribute is affine over the
// rectangle (axis-aligned UVs) both planes come out bit-identical, which lets the quad fast path
// reproduce the triangle path exactly.

#include <array>
#include <cstdint>

#include "fixed_point.h"

namespace dsb::render {

struct AttributePlane {
  FixedPoint anchor{};
  double origin = 0.0;  ///< The value at the anchor.
  double step_x = 0.0;  ///< Change per subpixel to the right.
  double step_y = 0.0;  ///< Change per subpixel downwards.

  /// The value at subpixel coordinates (x, y).
  [[nodiscard]] double At(std::int64_t x, std::int64_t y) const noexcept {
    const auto dx = static_cast<double>(x - anchor.x);
    const auto dy = static_cast<double>(y - anchor.y);
    return (origin + (step_x * dx)) + (step_y * dy);
  }
};

/// The plane through three vertices carrying `values`. The vertices must not be collinear.
[[nodiscard]] inline AttributePlane MakeAttributePlane(
    const std::array<FixedPoint, 3>& positions, const std::array<double, 3>& values) noexcept {
  const FixedPoint& a = positions[0];
  const std::int64_t x1 = std::int64_t{positions[1].x} - a.x;
  const std::int64_t y1 = std::int64_t{positions[1].y} - a.y;
  const std::int64_t x2 = std::int64_t{positions[2].x} - a.x;
  const std::int64_t y2 = std::int64_t{positions[2].y} - a.y;
  // Exact in int64 (coordinates are clamped to 2^28 subpixels), rounded once to double.
  const auto determinant = static_cast<double>((x1 * y2) - (x2 * y1));
  const double d1 = values[1] - values[0];
  const double d2 = values[2] - values[0];
  return {
      .anchor = a,
      .origin = values[0],
      .step_x = ((d1 * static_cast<double>(y2)) - (d2 * static_cast<double>(y1))) / determinant,
      .step_y = ((d2 * static_cast<double>(x1)) - (d1 * static_cast<double>(x2))) / determinant};
}

}  // namespace dsb::render
