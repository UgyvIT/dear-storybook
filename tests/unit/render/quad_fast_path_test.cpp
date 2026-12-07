#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "dsb/base/random.h"

#include "fixed_point.h"
#include "quad_raster.h"
#include "support/image_matchers.h"
#include "triangle_raster.h"

namespace dsb::render {
namespace {

using ::testing::Field;
using ::testing::Optional;

constexpr int kTargetWidth = 48;
constexpr int kTargetHeight = 40;

RasterVertex Vertex(std::int32_t x, std::int32_t y, float u, float v, Rgba8 colour) {
  return {.position = {x, y}, .u = u, .v = v, .colour = colour};
}

// Corners a, b, c, d of a rectangle from (x0, y0) to (x1, y1) with axis-aligned UVs, traversed
// clockwise (a -> b along the top) or counter-clockwise (a -> b down the left side).
std::array<RasterVertex, 4> Rectangle(std::array<std::int32_t, 4> xy, std::array<float, 4> uv,
                                      Rgba8 colour, bool clockwise) {
  const auto [x0, y0, x1, y1] = xy;
  const auto [u0, v0, u1, v1] = uv;
  const RasterVertex a = Vertex(x0, y0, u0, v0, colour);
  const RasterVertex c = Vertex(x1, y1, u1, v1, colour);
  const RasterVertex beside = Vertex(x1, y0, u1, v0, colour);
  const RasterVertex below = Vertex(x0, y1, u0, v1, colour);
  return clockwise ? std::array{a, beside, c, below} : std::array{a, below, c, beside};
}

class RandomScene {
 public:
  explicit RandomScene(std::uint64_t seed) : random_(seed) {
    texels_.resize(std::size_t{5} * 7 * 4);
    for (std::uint8_t& byte : texels_) {
      byte = Byte();
    }
    for (Rgba8& pixel : background_.Pixels()) {
      pixel = {Byte(), Byte(), Byte(), Byte()};
    }
  }

  [[nodiscard]] TextureView Texture() const {
    return {.pixels = texels_.data(), .width = 5, .height = 7};
  }
  [[nodiscard]] const Image& Background() const { return background_; }

  // Rectangles of every kind ImGui draws: subpixel geometry with arbitrary UVs, pixel-aligned
  // glyphs mapping texels onto pixels, solid fills with one UV, and shapes larger than the target.
  std::array<RasterVertex, 4> NextRectangle() {
    const int kind = static_cast<int>(random_.NextInt(0, 3));
    const std::int32_t scale = kind == 1 ? kSubpixelScale : 1;
    const std::int32_t span = kind == 3 ? 200 * kSubpixelScale : 40 * kSubpixelScale;
    const std::int32_t x0 = Coordinate(-10 * kSubpixelScale, 50 * kSubpixelScale) / scale * scale;
    const std::int32_t y0 = Coordinate(-10 * kSubpixelScale, 42 * kSubpixelScale) / scale * scale;
    const std::int32_t x1 = x0 + (std::max(Coordinate(1, span) / scale, 1) * scale);
    const std::int32_t y1 = y0 + (std::max(Coordinate(1, span) / scale, 1) * scale);
    std::array<float, 4> uv{Uv(), Uv(), Uv(), Uv()};
    if (kind == 2) {
      uv = {uv[0], uv[1], uv[0], uv[1]};
    }
    return Rectangle({x0, y0, x1, y1}, uv, Colour(), random_.NextBool());
  }

  Rect NextClip() {
    const int x = static_cast<int>(random_.NextInt(0, kTargetWidth - 1));
    const int y = static_cast<int>(random_.NextInt(0, kTargetHeight - 1));
    return {x, y, static_cast<int>(random_.NextInt(1, kTargetWidth - x)),
            static_cast<int>(random_.NextInt(1, kTargetHeight - y))};
  }

 private:
  std::uint8_t Byte() { return static_cast<std::uint8_t>(random_.NextInt(0, 255)); }
  std::int32_t Coordinate(std::int32_t low, std::int32_t high) {
    return static_cast<std::int32_t>(random_.NextInt(low, high));
  }
  float Uv() { return static_cast<float>((random_.NextDouble() * 1.6) - 0.3); }
  Rgba8 Colour() {
    const std::array<std::uint8_t, 3> alphas{0, 255, Byte()};
    return {Byte(), Byte(), Byte(), alphas[static_cast<std::size_t>(random_.NextInt(0, 2))]};
  }

  Random random_;
  std::vector<std::uint8_t> texels_;
  Image background_{kTargetWidth, kTargetHeight};
};

// The fast path must reproduce the triangle path pixel for pixel, or snapshots would depend on
// which path drew them.
TEST(QuadFastPath, MatchesTheTrianglePathExactly) {
  RandomScene scene(5150);  // fixed seed: the test is deterministic
  for (int i = 0; i < 5000; ++i) {
    const std::array<RasterVertex, 4> quad = scene.NextRectangle();
    const Rect clip = scene.NextClip();
    Image by_triangles = scene.Background();
    RasterStats triangle_stats;
    RasterizeTriangle({quad[0], quad[1], quad[2]}, scene.Texture(), clip, by_triangles,
                      triangle_stats);
    RasterizeTriangle({quad[0], quad[2], quad[3]}, scene.Texture(), clip, by_triangles,
                      triangle_stats);

    const std::optional<QuadSetup> setup = SetupQuad(quad);
    if (!setup) {
      FAIL() << "rectangle " << i << " was not recognised";
    }
    Image by_quad = scene.Background();
    RasterStats quad_stats;
    RasterizeQuad(*setup, scene.Texture(), clip, by_quad, quad_stats);

    ASSERT_THAT(by_quad, testing::ImageEq(by_triangles)) << "rectangle " << i;
    ASSERT_EQ(quad_stats.pixels, triangle_stats.pixels) << "rectangle " << i;
  }
}

constexpr Rgba8 kWhite{255, 255, 255, 255};
constexpr std::array<float, 4> kUv{0.0F, 0.0F, 1.0F, 1.0F};

TEST(SetupQuad, AcceptsBothTraversals) {
  EXPECT_TRUE(SetupQuad(Rectangle({0, 0, 512, 256}, kUv, kWhite, true)));
  EXPECT_TRUE(SetupQuad(Rectangle({0, 0, 512, 256}, kUv, kWhite, false)));
}

TEST(SetupQuad, CoversPixelCentresInsideTheRectangle) {
  // From (0.5, 0.5) to (2.5, 1.5) pixels: centres 0.5 and 1.5 across, 0.5 down.
  EXPECT_THAT(SetupQuad(Rectangle({128, 128, 640, 384}, kUv, kWhite, true)),
              Optional(Field(&QuadSetup::bounds, Rect{0, 0, 2, 1})));
}

TEST(SetupQuad, RejectsMixedColours) {
  std::array<RasterVertex, 4> quad = Rectangle({0, 0, 512, 512}, kUv, kWhite, true);
  quad[3].colour = {255, 0, 0, 255};
  EXPECT_FALSE(SetupQuad(quad));
}

TEST(SetupQuad, RejectsRotatedTextureCoordinates) {
  std::array<RasterVertex, 4> quad = Rectangle({0, 0, 512, 512}, kUv, kWhite, true);
  std::swap(quad[1].u, quad[3].u);  // u now changes down the rectangle
  std::swap(quad[1].v, quad[3].v);
  EXPECT_FALSE(SetupQuad(quad));
}

TEST(SetupQuad, RejectsShapesThatAreNotAxisAlignedRectangles) {
  std::array<RasterVertex, 4> sheared = Rectangle({0, 0, 512, 512}, kUv, kWhite, true);
  sheared[3].position.x += 64;
  EXPECT_FALSE(SetupQuad(sheared));
  std::array<RasterVertex, 4> folded = Rectangle({0, 0, 512, 512}, kUv, kWhite, true);
  folded[3] = folded[1];  // both triangles on the same side of the diagonal
  EXPECT_FALSE(SetupQuad(folded));
  std::array<RasterVertex, 4> adjacent = Rectangle({0, 0, 512, 512}, kUv, kWhite, true);
  std::swap(adjacent[1], adjacent[2]);  // a and c share an edge instead of a diagonal
  EXPECT_FALSE(SetupQuad(adjacent));
}

TEST(SetupQuad, RejectsDegenerateRectangles) {
  EXPECT_FALSE(SetupQuad(Rectangle({0, 0, 0, 512}, kUv, kWhite, true)));
  EXPECT_FALSE(SetupQuad(Rectangle({0, 0, 512, 0}, kUv, kWhite, true)));
}

}  // namespace
}  // namespace dsb::render
