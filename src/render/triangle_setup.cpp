#include "triangle_setup.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <utility>

namespace dsb::render {
namespace {

// Twice the signed area of a, b, c; positive when clockwise on a y-down screen.
std::int64_t SignedArea(const FixedPoint& a, const FixedPoint& b, const FixedPoint& c) {
  return (std::int64_t{b.x - a.x} * (c.y - a.y)) - (std::int64_t{b.y - a.y} * (c.x - a.x));
}

// With positive area, the inside is where every edge function is >= 0. A pixel centre exactly
// on an edge belongs to the triangle if the edge is a top edge (horizontal, inside below: it
// runs towards +x) or a left edge (it runs up, towards -y).
EdgeFunction MakeEdge(const FixedPoint& a, const FixedPoint& b) {
  const std::int64_t dx = std::int64_t{b.x} - a.x;
  const std::int64_t dy = std::int64_t{b.y} - a.y;
  return {.step_x = -dy * kSubpixelScale,
          .step_y = dx * kSubpixelScale,
          .origin = (dx * (kHalfPixel - a.y)) - (dy * (kHalfPixel - a.x)),
          .top_left = (dy == 0 && dx > 0) || dy < 0};
}

// The pixels whose centres x * 256 + 128 lie in [lo, hi].
std::pair<int, int> CentreRange(std::int32_t lo, std::int32_t hi) {
  return {static_cast<int>(CeilDiv(std::int64_t{lo} - kHalfPixel, kSubpixelScale)),
          static_cast<int>(FloorDiv(std::int64_t{hi} - kHalfPixel, kSubpixelScale))};
}

Rect CentreBounds(const std::array<FixedPoint, 3>& v) {
  const auto [x0, x1] =
      CentreRange(std::min({v[0].x, v[1].x, v[2].x}), std::max({v[0].x, v[1].x, v[2].x}));
  const auto [y0, y1] =
      CentreRange(std::min({v[0].y, v[1].y, v[2].y}), std::max({v[0].y, v[1].y, v[2].y}));
  return {x0, y0, std::max(0, x1 - x0 + 1), std::max(0, y1 - y0 + 1)};
}

}  // namespace

std::optional<TriangleSetup> SetupTriangle(const std::array<FixedPoint, 3>& vertices) {
  TriangleSetup setup;
  std::array<FixedPoint, 3> v = vertices;
  setup.area = SignedArea(v[0], v[1], v[2]);
  if (setup.area == 0) {
    return std::nullopt;
  }
  if (setup.area < 0) {
    std::swap(v[1], v[2]);
    setup.vertex_order = {0, 2, 1};
    setup.area = -setup.area;
  }
  setup.edges = {MakeEdge(v[1], v[2]), MakeEdge(v[2], v[0]), MakeEdge(v[0], v[1])};
  setup.bounds = CentreBounds(v);
  return setup;
}

}  // namespace dsb::render
