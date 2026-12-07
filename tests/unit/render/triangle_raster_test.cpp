#include "triangle_raster.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <optional>
#include <random>
#include <vector>

#include <gtest/gtest.h>

#include "support/image_matchers.h"
#include "triangle_setup.h"

namespace dsb::render {
namespace {

using testing::HasPixel;

constexpr Rgba8 kBlack{0, 0, 0, 255};
constexpr Rgba8 kWhite{255, 255, 255, 255};
constexpr Rgba8 kRed{255, 0, 0, 255};
constexpr Rgba8 kGreen{0, 255, 0, 255};
constexpr Rgba8 kBlue{0, 0, 255, 255};

// A 1x1 white texture: solid fills sample it, as ImGui's white pixel.
class WhiteTexture {
 public:
  [[nodiscard]] TextureView View() const {
    return {.pixels = texel_.data(), .width = 1, .height = 1};
  }

 private:
  std::array<std::uint8_t, 4> texel_{255, 255, 255, 255};
};

RasterVertex Vertex(float x, float y, Rgba8 colour, float u = 0.5F, float v = 0.5F) {
  return {.position = ToFixed(x, y), .u = u, .v = v, .colour = colour};
}

int CountPixels(const Image& image, Rgba8 colour) {
  int count = 0;
  for (const Rgba8 pixel : image.Pixels()) {
    count += pixel == colour ? 1 : 0;
  }
  return count;
}

class TriangleRasterTest : public ::testing::Test {
 protected:
  void Draw(const std::array<RasterVertex, 3>& vertices, const Rect& clip) {
    RasterizeTriangle(vertices, white_.View(), clip, target_, stats_);
  }
  void Draw(const std::array<RasterVertex, 3>& vertices) { Draw(vertices, target_.Bounds()); }

  WhiteTexture white_;
  Image target_{16, 16, kBlack};
  RasterStats stats_;
};

TEST_F(TriangleRasterTest, FillsTheCoveredPixels) {
  Draw({Vertex(0, 0, kRed), Vertex(8, 0, kRed), Vertex(0, 8, kRed)});
  EXPECT_EQ(CountPixels(target_, kRed), 28);  // centres strictly below the hypotenuse x + y = 8
  EXPECT_THAT(target_, HasPixel(0, 0, kRed));
  EXPECT_THAT(target_, HasPixel(6, 0, kRed));
  EXPECT_THAT(target_, HasPixel(7, 0, kBlack));  // centre (7.5, 0.5) is outside
  EXPECT_EQ(stats_.triangles, 1);
  EXPECT_EQ(stats_.pixels, 28);
}

TEST_F(TriangleRasterTest, DrawsBothWindingsIdentically) {
  Draw({Vertex(1, 1, kRed), Vertex(13, 4, kRed), Vertex(5, 14, kRed)});
  const Image clockwise = target_;
  target_ = Image(16, 16, kBlack);
  Draw({Vertex(1, 1, kRed), Vertex(5, 14, kRed), Vertex(13, 4, kRed)});
  EXPECT_THAT(target_, testing::ImageEq(clockwise));
}

TEST_F(TriangleRasterTest, StaysInsideTheClipRectangle) {
  Draw({Vertex(0, 0, kRed), Vertex(16, 0, kRed), Vertex(0, 16, kRed)}, {2, 3, 4, 2});
  EXPECT_EQ(CountPixels(target_, kRed), 8);
  EXPECT_THAT(target_, HasPixel(2, 3, kRed));
  EXPECT_THAT(target_, HasPixel(5, 4, kRed));
  EXPECT_THAT(target_, HasPixel(1, 3, kBlack));
  EXPECT_THAT(target_, HasPixel(2, 5, kBlack));
}

TEST_F(TriangleRasterTest, SkipsDegenerateAndClippedAwayTriangles) {
  Draw({Vertex(0, 0, kRed), Vertex(4, 4, kRed), Vertex(8, 8, kRed)});
  Draw({Vertex(0, 0, kRed), Vertex(8, 0, kRed), Vertex(0, 8, kRed)}, {10, 10, 4, 4});
  Draw({Vertex(-9, -9, kRed), Vertex(-1, -9, kRed), Vertex(-9, -1, kRed)});
  EXPECT_EQ(CountPixels(target_, kBlack), 256);
  EXPECT_EQ(stats_.triangles, 0);
}

TEST_F(TriangleRasterTest, InterpolatesVertexColours) {
  // Vertices on pixel centres: those pixels get the exact vertex colour.
  Draw({Vertex(0.5F, 0.5F, kRed), Vertex(12.5F, 0.5F, kGreen), Vertex(0.5F, 12.5F, kBlue)});
  EXPECT_THAT(target_, HasPixel(0, 0, kRed));
  EXPECT_THAT(target_, HasPixel(6, 0, (Rgba8{128, 128, 0, 255})));  // halfway red -> green
  EXPECT_THAT(target_, HasPixel(4, 4, (Rgba8{85, 85, 85, 255})));   // the centroid
}

TEST_F(TriangleRasterTest, BlendsTranslucentColours) {
  Draw({Vertex(0, 0, {255, 255, 255, 128}), Vertex(8, 0, {255, 255, 255, 128}),
        Vertex(0, 8, {255, 255, 255, 128})});
  EXPECT_THAT(target_, HasPixel(1, 1, (Rgba8{128, 128, 128, 255})));
}

TEST_F(TriangleRasterTest, CoversSharedEdgesOnce) {
  // A translucent quad split along its diagonal: blending twice anywhere would show a seam.
  const Rgba8 translucent{255, 255, 255, 100};
  const RasterVertex a = Vertex(1.3F, 2.1F, translucent);
  const RasterVertex b = Vertex(14.6F, 1.0F, translucent);
  const RasterVertex c = Vertex(13.2F, 15.4F, translucent);
  const RasterVertex d = Vertex(0.5F, 12.5F, translucent);
  Draw({a, b, c});
  Draw({a, c, d});
  for (const Rgba8 pixel : target_.Pixels()) {
    EXPECT_TRUE(pixel == kBlack || pixel == (Rgba8{100, 100, 100, 255}))
        << ::testing::PrintToString(pixel);
  }
}

TEST_F(TriangleRasterTest, MapsTexelsOntoPixels) {
  // A 2x2 texture on a 2x2 pixel square: every pixel centre lands on a texel centre.
  const std::array<std::uint8_t, 16> bytes{255, 0, 0,   255, 0,   255, 0,   255,
                                           0,   0, 255, 255, 255, 255, 255, 255};
  const TextureView texture{.pixels = bytes.data(), .width = 2, .height = 2};
  const RasterVertex a = Vertex(4, 4, kWhite, 0, 0);
  const RasterVertex b = Vertex(6, 4, kWhite, 1, 0);
  const RasterVertex c = Vertex(6, 6, kWhite, 1, 1);
  const RasterVertex d = Vertex(4, 6, kWhite, 0, 1);
  RasterizeTriangle({a, b, c}, texture, target_.Bounds(), target_, stats_);
  RasterizeTriangle({a, c, d}, texture, target_.Bounds(), target_, stats_);
  EXPECT_THAT(target_, HasPixel(4, 4, kRed));
  EXPECT_THAT(target_, HasPixel(5, 4, kGreen));
  EXPECT_THAT(target_, HasPixel(4, 5, kBlue));
  EXPECT_THAT(target_, HasPixel(5, 5, kWhite));
  EXPECT_EQ(stats_.pixels, 4);
}

TEST_F(TriangleRasterTest, ModulatesTexelsByVertexColour) {
  const std::array<std::uint8_t, 4> grey{128, 128, 128, 255};
  const TextureView texture{.pixels = grey.data(), .width = 1, .height = 1};
  RasterizeTriangle({Vertex(0, 0, kRed), Vertex(8, 0, kRed), Vertex(0, 8, kRed)}, texture,
                    target_.Bounds(), target_, stats_);
  EXPECT_THAT(target_, HasPixel(1, 1, (Rgba8{128, 0, 0, 255})));
}

// Whether the triangle covers pixel (x, y) by the definition: all three edge functions cover
// its centre. The rasterizer must agree pixel for pixel, though it does not test each one. Not
// limited to the setup's bounds, which the rasterizer walks: bounds too tight would hide here.
bool CoversByDefinition(const std::optional<TriangleSetup>& setup, int x, int y) {
  return setup && std::ranges::all_of(setup->edges, [x, y](const EdgeFunction& edge) {
           return edge.Covers(edge.At(x, y));
         });
}

constexpr int kCoverageSize = 32;

// Random triangles over a 32 x 32 target: slivers, vertices on pixel centres and half pixels
// (so that centres fall exactly on edges and the top-left rule decides), both windings, and
// random clip rectangles.
class RandomTriangles {
 public:
  [[nodiscard]] std::array<RasterVertex, 3> Vertices() {
    std::array<RasterVertex, 3> vertices{};
    for (RasterVertex& vertex : vertices) {
      vertex = {.position = {Position(), Position()}, .u = 0.5F, .v = 0.5F, .colour = kWhite};
    }
    if (kind_(random_) == 0) {  // a sliver: the third vertex next to the second
      vertices[2].position = {vertices[1].position.x + 3, vertices[1].position.y - 200};
    }
    return vertices;
  }

  [[nodiscard]] Rect Clip() {
    const int x = pixel_(random_);
    const int y = pixel_(random_);
    return {x, y, std::uniform_int_distribution<int>(0, kCoverageSize - x)(random_),
            std::uniform_int_distribution<int>(0, kCoverageSize - y)(random_)};
  }

 private:
  std::int32_t Position() {
    std::int32_t value = coordinate_(random_);
    if (kind_(random_) == 0) {
      value -= value % kHalfPixel;  // on a pixel centre or edge
    }
    return value;
  }

  // NOLINTNEXTLINE(bugprone-random-generator-seed): the same triangles on every run.
  std::mt19937 random_{20261206U};
  std::uniform_int_distribution<std::int32_t> coordinate_{-4 * kSubpixelScale,
                                                          (kCoverageSize + 4) * kSubpixelScale};
  std::uniform_int_distribution<int> kind_{0, 3};
  std::uniform_int_distribution<int> pixel_{0, kCoverageSize - 1};
};

// Draws the triangle in opaque white over black and checks every pixel against the definition.
void ExpectCoverageByDefinition(const std::array<RasterVertex, 3>& vertices, const Rect& clip) {
  const WhiteTexture white;
  Image target(kCoverageSize, kCoverageSize, kBlack);
  RasterStats stats;
  RasterizeTriangle(vertices, white.View(), clip, target, stats);
  const std::optional<TriangleSetup> setup =
      SetupTriangle({vertices[0].position, vertices[1].position, vertices[2].position});
  std::int64_t covered = 0;
  for (int y = 0; y < kCoverageSize; ++y) {
    for (int x = 0; x < kCoverageSize; ++x) {
      const bool expected = clip.Contains(x, y) && CoversByDefinition(setup, x, y);
      covered += expected ? 1 : 0;
      ASSERT_EQ(target.At(x, y), expected ? kWhite : kBlack) << std::format("pixel ({}, {})", x, y);
    }
  }
  EXPECT_EQ(stats.pixels, covered);
}

TEST(TriangleRasterCoverage, MatchesTheEdgeFunctionsPixelForPixel) {
  RandomTriangles triangles;
  for (int round = 0; round < 3000; ++round) {
    SCOPED_TRACE(std::format("triangle {}", round));
    const std::array<RasterVertex, 3> vertices = triangles.Vertices();
    ExpectCoverageByDefinition(vertices, triangles.Clip());
    if (::testing::Test::HasFatalFailure()) {
      return;
    }
  }
}

}  // namespace
}  // namespace dsb::render
