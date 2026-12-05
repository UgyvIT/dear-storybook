#pragma once

// Triangle setup: integer edge functions with a consistent orientation and the top-left fill
// rule, so triangles that share an edge cover every pixel along it exactly once.

#include <array>
#include <cstdint>
#include <optional>

#include "dsb/image/image.h"

#include "fixed_point.h"

namespace dsb::render {

/// E(p) for one directed edge a -> b, evaluated at pixel centres:
/// E = (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x), in 1/65536 pixel^2.
struct EdgeFunction {
  std::int64_t step_x = 0;  ///< E(px + 1, py) - E(px, py)
  std::int64_t step_y = 0;  ///< E(px, py + 1) - E(px, py)
  std::int64_t origin = 0;  ///< E at the centre of pixel (0, 0)
  bool top_left = false;    ///< Pixels exactly on this edge belong to the triangle.

  /// E at the centre of pixel (px, py).
  [[nodiscard]] constexpr std::int64_t At(int px, int py) const noexcept {
    return origin + (step_x * px) + (step_y * py);
  }
  /// Whether a pixel with edge value `value` is on the inner side of this edge.
  [[nodiscard]] constexpr bool Covers(std::int64_t value) const noexcept {
    return value > 0 || (value == 0 && top_left);
  }
};

/// A non-degenerate triangle ready for rasterization. Vertices are ordered so that the area is
/// positive (clockwise on screen, where y points down); edges[i] is the edge opposite vertex i,
/// so edges[i].At(p) / area is the barycentric weight of vertex i at p.
struct TriangleSetup {
  std::array<EdgeFunction, 3> edges{};
  std::int64_t area = 0;  ///< Twice the triangle's area, in 1/65536 pixel^2; always > 0.
  /// Input index of each ordered vertex: {0, 1, 2}, or {0, 2, 1} when the winding was flipped.
  std::array<int, 3> vertex_order{0, 1, 2};
  Rect bounds{};  ///< Pixels whose centres lie inside the bounding box (not clipped).
};

/// Sets up a triangle; std::nullopt for zero area. ImGui emits both windings, so either is
/// accepted.
[[nodiscard]] std::optional<TriangleSetup> SetupTriangle(const std::array<FixedPoint, 3>& vertices);

}  // namespace dsb::render
