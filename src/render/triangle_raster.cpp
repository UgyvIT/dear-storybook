#include "triangle_raster.h"

#include <algorithm>
#include <cmath>
#include <optional>

#include "attribute_plane.h"
#include "blend.h"
#include "triangle_setup.h"

namespace dsb::render {
namespace {

using EdgeValues = std::array<std::int64_t, 3>;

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
// white pixel) sample their texel once; flat colours skip interpolation. Both shortcuts give
// exactly what interpolation would.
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
  }

  [[nodiscard]] Rgba8 Shade(int px, int py) const {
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
};

bool CoversAll(const TriangleSetup& setup, const EdgeValues& values) {
  return setup.edges[0].Covers(values[0]) && setup.edges[1].Covers(values[1])
         && setup.edges[2].Covers(values[2]);
}

void RasterizeRow(const TriangleSetup& setup, const TriangleShader& shader, const Rect& area, int y,
                  Image& target, RasterStats& stats) {
  EdgeValues values{setup.edges[0].At(area.x, y), setup.edges[1].At(area.x, y),
                    setup.edges[2].At(area.x, y)};
  for (int x = area.x; x < area.Right(); ++x) {
    if (CoversAll(setup, values)) {
      Rgba8& pixel = target.At(x, y);
      pixel = BlendOver(pixel, shader.Shade(x, y));
      ++stats.pixels;
    }
    for (std::size_t i = 0; i < 3; ++i) {
      values[i] += setup.edges[i].step_x;
    }
  }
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
