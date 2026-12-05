#include "triangle_raster.h"

#include <algorithm>
#include <cmath>
#include <optional>

#include "blend.h"
#include "triangle_setup.h"

namespace dsb::render {
namespace {

using EdgeValues = std::array<std::int64_t, 3>;
using Weights = std::array<double, 3>;

// The fixed evaluation order keeps the result identical everywhere (no contraction is allowed
// in this library).
double Interpolate(const Weights& w, double a, double b, double c) {
  return ((w[0] * a) + (w[1] * b)) + (w[2] * c);
}

// An interpolated colour channel, rounded half up.
std::uint8_t Channel(const Weights& w, std::uint8_t a, std::uint8_t b, std::uint8_t c) {
  const double value = std::floor(Interpolate(w, a, b, c) + 0.5);
  return static_cast<std::uint8_t>(std::clamp(value, 0.0, 255.0));
}

// Shades pixels of one triangle from its edge values. Solid fills (one UV for all vertices,
// such as ImGui's white pixel) sample their texel once; flat colours skip interpolation.
class TriangleShader {
 public:
  TriangleShader(const std::array<RasterVertex, 3>& input, const TriangleSetup& setup,
                 const TextureView& texture)
      : texture_(texture), inverse_area_(1.0 / static_cast<double>(setup.area)) {
    for (std::size_t i = 0; i < 3; ++i) {
      vertices_[i] = input[static_cast<std::size_t>(setup.vertex_order[i])];
    }
    const auto same = [&](auto member) {
      return member(vertices_[0]) == member(vertices_[1])
             && member(vertices_[0]) == member(vertices_[2]);
    };
    flat_colour_ = same([](const RasterVertex& v) { return v.colour; });
    if (same([](const RasterVertex& v) { return v.u; })
        && same([](const RasterVertex& v) { return v.v; })) {
      constant_texel_ = SampleBilinear(texture_, vertices_[0].u, vertices_[0].v);
    }
  }

  [[nodiscard]] Rgba8 Shade(const EdgeValues& edges) const {
    const Weights w{static_cast<double>(edges[0]) * inverse_area_,
                    static_cast<double>(edges[1]) * inverse_area_,
                    static_cast<double>(edges[2]) * inverse_area_};
    return Modulate(Texel(w), flat_colour_ ? vertices_[0].colour : Colour(w));
  }

 private:
  [[nodiscard]] Rgba8 Texel(const Weights& w) const {
    if (constant_texel_) {
      return *constant_texel_;
    }
    const double u = Interpolate(w, vertices_[0].u, vertices_[1].u, vertices_[2].u);
    const double v = Interpolate(w, vertices_[0].v, vertices_[1].v, vertices_[2].v);
    return SampleBilinear(texture_, u, v);
  }

  [[nodiscard]] Rgba8 Colour(const Weights& w) const {
    const Rgba8& c0 = vertices_[0].colour;
    const Rgba8& c1 = vertices_[1].colour;
    const Rgba8& c2 = vertices_[2].colour;
    return {Channel(w, c0.r, c1.r, c2.r), Channel(w, c0.g, c1.g, c2.g),
            Channel(w, c0.b, c1.b, c2.b), Channel(w, c0.a, c1.a, c2.a)};
  }

  TextureView texture_;
  std::array<RasterVertex, 3> vertices_{};
  double inverse_area_;
  bool flat_colour_ = false;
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
      pixel = BlendOver(pixel, shader.Shade(values));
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
  const TriangleShader shader(vertices, *setup, texture);
  for (int y = area.y; y < area.Bottom(); ++y) {
    RasterizeRow(*setup, shader, area, y, target, stats);
  }
}

}  // namespace dsb::render
