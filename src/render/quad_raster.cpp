#include "quad_raster.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "dsb/image/ops.h"

#include "blend.h"
#include "fixed_point.h"

namespace dsb::render {
namespace {

// Column taps of rectangles up to this width live on the stack (glyphs, most frames).
constexpr int kStackColumns = 128;

bool SamePlane(const AttributePlane& first, const AttributePlane& second) {
  return first.origin == second.origin && first.step_x == second.step_x
         && first.step_y == second.step_y;
}

// Whether a and c are opposite corners and b, d the two others, in either order.
bool IsRectangle(FixedPoint a, FixedPoint b, FixedPoint c, FixedPoint d) {
  if (a.x == c.x || a.y == c.y) {
    return false;
  }
  const FixedPoint beside_a{c.x, a.y};  // shares a's row
  const FixedPoint below_a{a.x, c.y};   // shares a's column
  return (b == beside_a && d == below_a) || (b == below_a && d == beside_a);
}

// The plane of one attribute, if triangles (a, b, c) and (a, c, d) agree on it bit for bit.
template <class Member>
std::optional<AttributePlane> SharedPlane(const std::array<RasterVertex, 4>& quad, Member member) {
  const auto value = [&](std::size_t i) { return static_cast<double>(member(quad[i])); };
  const AttributePlane first = MakeAttributePlane(
      {quad[0].position, quad[1].position, quad[2].position}, {value(0), value(1), value(2)});
  const AttributePlane second = MakeAttributePlane(
      {quad[0].position, quad[2].position, quad[3].position}, {value(0), value(2), value(3)});
  if (!SamePlane(first, second)) {
    return std::nullopt;
  }
  return first;
}

// The pixels whose centres lie in [low, high) along one axis, as [first, last).
std::pair<int, int> CoveredPixels(std::int32_t low, std::int32_t high) {
  return {static_cast<int>(CeilDiv(std::int64_t{low} - kHalfPixel, kSubpixelScale)),
          static_cast<int>(CeilDiv(std::int64_t{high} - kHalfPixel, kSubpixelScale))};
}

// One shade for the whole rectangle. BlendOver with alpha 255 replaces and with alpha 0 keeps
// the target exactly, so those cases need no per-pixel arithmetic.
void DrawUniform(Rgba8 shade, const Rect& area, Image& target) {
  if (shade.a == 255) {
    Fill(target, area, shade);
    return;
  }
  if (shade.a == 0) {
    return;
  }
  for (int y = area.y; y < area.Bottom(); ++y) {
    for (int x = area.x; x < area.Right(); ++x) {
      Rgba8& pixel = target.At(x, y);
      pixel = BlendOver(pixel, shade);
    }
  }
}

// u varies only by column and v only by row: one tap per column, one per row.
void DrawTextured(const QuadSetup& quad, const TextureView& texture, const Rect& area,
                  std::span<TexelTap> columns, Image& target) {
  const std::int64_t first_row = PixelCentre(area.y);
  const std::int64_t first_column = PixelCentre(area.x);
  for (std::size_t i = 0; i < columns.size(); ++i) {
    const std::int64_t x = PixelCentre(area.x + static_cast<int>(i));
    columns[i] = MakeTexelTap(quad.u.At(x, first_row), texture.width);
  }
  for (int y = area.y; y < area.Bottom(); ++y) {
    const TexelTap row = MakeTexelTap(quad.v.At(first_column, PixelCentre(y)), texture.height);
    for (std::size_t i = 0; i < columns.size(); ++i) {
      Rgba8& pixel = target.At(area.x + static_cast<int>(i), y);
      pixel = BlendOver(pixel, Modulate(SampleTaps(texture, columns[i], row), quad.colour));
    }
  }
}

}  // namespace

std::optional<QuadSetup> SetupQuad(const std::array<RasterVertex, 4>& vertices) {
  const auto& [a, b, c, d] = vertices;
  if (!IsRectangle(a.position, b.position, c.position, d.position)) {
    return std::nullopt;
  }
  if (b.colour != a.colour || c.colour != a.colour || d.colour != a.colour) {
    return std::nullopt;
  }
  const std::optional<AttributePlane> u =
      SharedPlane(vertices, [](const RasterVertex& vertex) { return vertex.u; });
  const std::optional<AttributePlane> v =
      SharedPlane(vertices, [](const RasterVertex& vertex) { return vertex.v; });
  if (!u || !v || u->step_y != 0.0 || v->step_x != 0.0) {
    return std::nullopt;
  }
  const auto [left, right] =
      CoveredPixels(std::min(a.position.x, c.position.x), std::max(a.position.x, c.position.x));
  const auto [top, bottom] =
      CoveredPixels(std::min(a.position.y, c.position.y), std::max(a.position.y, c.position.y));
  return QuadSetup{
      .bounds = {left, top, right - left, bottom - top}, .u = *u, .v = *v, .colour = a.colour};
}

void RasterizeQuad(const QuadSetup& quad, const TextureView& texture, const Rect& clip,
                   Image& target, RasterStats& stats) {
  const Rect area = Intersect(quad.bounds, clip);
  if (area.Empty()) {
    return;
  }
  ++stats.quads;
  stats.pixels += std::int64_t{area.width} * area.height;
  if (quad.u.step_x == 0.0 && quad.v.step_y == 0.0) {  // one UV, such as the white pixel
    const Rgba8 texel = SampleBilinear(texture, quad.u.origin, quad.v.origin);
    DrawUniform(Modulate(texel, quad.colour), area, target);
    return;
  }
  const auto width = static_cast<std::size_t>(area.width);
  if (area.width <= kStackColumns) {
    std::array<TexelTap, kStackColumns> columns{};
    DrawTextured(quad, texture, area, std::span(columns).first(width), target);
  } else {
    std::vector<TexelTap> columns(width);
    DrawTextured(quad, texture, area, columns, target);
  }
}

}  // namespace dsb::render
