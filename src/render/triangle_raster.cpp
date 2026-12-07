#include "triangle_raster.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

#include "attribute_plane.h"
#include "blend.h"
#include "triangle_setup.h"

namespace dsb::render {
namespace {

template <class Member>
bool Uniform(const std::array<RasterVertex, 3>& vertices, Member member) {
  return member(vertices[0]) == member(vertices[1]) && member(vertices[0]) == member(vertices[2]);
}

template <class Member>
AttributePlane PlaneOf(const std::array<RasterVertex, 3>& vertices, Member member) {
  return MakeAttributePlane(
      {vertices[0].position, vertices[1].position, vertices[2].position},
      {static_cast<double>(member(vertices[0])), static_cast<double>(member(vertices[1])),
       static_cast<double>(member(vertices[2]))});
}

// An interpolated colour channel, rounded half up.
std::uint8_t Channel(const AttributePlane& plane, std::int64_t x, std::int64_t y) {
  const double value = std::floor(plane.At(x, y) + 0.5);
  return static_cast<std::uint8_t>(std::clamp(value, 0.0, 255.0));
}

// Shades the pixels of one triangle. Solid fills (one UV for all vertices, such as ImGui's
// white pixel) sample their texel once; flat colours skip interpolation; a solid fill in a flat
// colour is one colour for every pixel. These shortcuts give exactly what interpolation would.
class TriangleShader {
 public:
  TriangleShader(const std::array<RasterVertex, 3>& vertices, const TextureView& texture)
      : texture_(texture),
        u_(PlaneOf(vertices, [](const RasterVertex& v) { return v.u; })),
        v_(PlaneOf(vertices, [](const RasterVertex& v) { return v.v; })) {
    if (Uniform(vertices, [](const RasterVertex& v) { return v.colour; })) {
      flat_colour_ = vertices[0].colour;
    } else {
      colour_ = {PlaneOf(vertices, [](const RasterVertex& v) { return v.colour.r; }),
                 PlaneOf(vertices, [](const RasterVertex& v) { return v.colour.g; }),
                 PlaneOf(vertices, [](const RasterVertex& v) { return v.colour.b; }),
                 PlaneOf(vertices, [](const RasterVertex& v) { return v.colour.a; })};
    }
    if (Uniform(vertices, [](const RasterVertex& v) { return v.u; })
        && Uniform(vertices, [](const RasterVertex& v) { return v.v; })) {
      constant_texel_ = SampleBilinear(texture_, vertices[0].u, vertices[0].v);
    }
    if (constant_texel_ && flat_colour_) {
      constant_ = Modulate(*constant_texel_, *flat_colour_);
    }
  }

  [[nodiscard]] Rgba8 Shade(int px, int py) const {
    if (constant_) {
      return *constant_;
    }
    const std::int64_t x = PixelCentre(px);
    const std::int64_t y = PixelCentre(py);
    const Rgba8 texel =
        constant_texel_ ? *constant_texel_ : SampleBilinear(texture_, u_.At(x, y), v_.At(x, y));
    const Rgba8 colour = flat_colour_ ? *flat_colour_
                                      : Rgba8{Channel(colour_[0], x, y), Channel(colour_[1], x, y),
                                              Channel(colour_[2], x, y), Channel(colour_[3], x, y)};
    return Modulate(texel, colour);
  }

 private:
  TextureView texture_;
  AttributePlane u_;
  AttributePlane v_;
  std::array<AttributePlane, 4> colour_{};  // r, g, b, a; unused for flat colours
  std::optional<Rgba8> flat_colour_;
  std::optional<Rgba8> constant_texel_;
  std::optional<Rgba8> constant_;  // both of the above, modulated
};

// Columns of a row, as offsets from its first pixel; empty when first > last.
struct Span {
  std::int64_t first = 0;
  std::int64_t last = -1;
};

// Narrows `span` to the columns that `edge` covers, given its value at offset 0. Along a row the
// edge function is linear, value + step_x * k, and EdgeFunction::Covers asks for > 0, or >= 0 on
// a top-left edge: one integer division finds the boundary, exactly where testing every pixel
// would. Long thin triangles, such as the fan ImGui makes of a rounded rectangle, then cost
// their area instead of their bounding box.
void NarrowToEdge(const EdgeFunction& edge, std::int64_t value, Span& span) {
  const std::int64_t least = edge.top_left ? 0 : 1;
  if (edge.step_x > 0) {
    span.first = std::max(span.first, CeilDiv(least - value, edge.step_x));
  } else if (edge.step_x < 0) {
    span.last = std::min(span.last, FloorDiv(value - least, -edge.step_x));
  } else if (value < least) {
    span.last = span.first - 1;
  }
}

void RasterizeRow(const TriangleSetup& setup, const TriangleShader& shader, const Rect& area, int y,
                  Image& target, RasterStats& stats) {
  Span span{.first = 0, .last = area.width - 1};
  for (const EdgeFunction& edge : setup.edges) {
    NarrowToEdge(edge, edge.At(area.x, y), span);
  }
  if (span.first > span.last) {
    return;
  }
  const int first = area.x + static_cast<int>(span.first);
  const int last = area.x + static_cast<int>(span.last);
  for (int x = first; x <= last; ++x) {
    Rgba8& pixel = target.At(x, y);
    pixel = BlendOver(pixel, shader.Shade(x, y));
  }
  stats.pixels += last - first + 1;
}

}  // namespace

void RasterizeTriangle(const std::array<RasterVertex, 3>& vertices, const TextureView& texture,
                       const Rect& clip, Image& target, RasterStats& stats) {
  const std::optional<TriangleSetup> setup =
      SetupTriangle({vertices[0].position, vertices[1].position, vertices[2].position});
  if (!setup) {
    return;
  }
  const Rect area = Intersect(setup->bounds, clip);
  if (area.Empty()) {
    return;
  }
  ++stats.triangles;
  const TriangleShader shader(vertices, texture);
  for (int y = area.y; y < area.Bottom(); ++y) {
    RasterizeRow(*setup, shader, area, y, target, stats);
  }
}

}  // namespace dsb::render
