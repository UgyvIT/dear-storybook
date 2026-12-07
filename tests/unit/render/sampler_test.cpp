#include "sampler.h"

#include <array>
#include <cstdint>
#include <limits>
#include <vector>

#include <gtest/gtest.h>

#include "support/image_matchers.h"

namespace dsb::render {
namespace {

constexpr Rgba8 kRed{255, 0, 0, 255};
constexpr Rgba8 kBlue{0, 0, 255, 255};
constexpr Rgba8 kClear{0, 0, 0, 0};
constexpr Rgba8 kWhite{255, 255, 255, 255};

// An RGBA texture owning its pixels.
class TestTexture {
 public:
  TestTexture(int width, int height, const std::vector<Rgba8>& texels)
      : width_(width), height_(height) {
    for (const Rgba8 texel : texels) {
      bytes_.insert(bytes_.end(), {texel.r, texel.g, texel.b, texel.a});
    }
  }
  [[nodiscard]] TextureView View() const {
    return {.pixels = bytes_.data(), .width = width_, .height = height_};
  }

 private:
  int width_;
  int height_;
  std::vector<std::uint8_t> bytes_;
};

// The u coordinate of the centre of texel i in a texture `size` texels wide.
double Centre(int i, int size) {
  return (i + 0.5) / size;
}

TEST(TextureView, ReadsRgbaTexels) {
  const TestTexture texture(2, 1, {kRed, kBlue});
  EXPECT_EQ(texture.View().Texel(0, 0), kRed);
  EXPECT_EQ(texture.View().Texel(1, 0), kBlue);
}

TEST(TextureView, ReadsAlphaTexelsAsWhite) {
  const std::array<std::uint8_t, 2> coverage{0, 200};
  const TextureView view{
      .pixels = coverage.data(), .width = 2, .height = 1, .format = TexelFormat::kAlpha8};
  EXPECT_EQ(view.Texel(0, 0), (Rgba8{255, 255, 255, 0}));
  EXPECT_EQ(view.Texel(1, 0), (Rgba8{255, 255, 255, 200}));
}

TEST(TextureView, ClampsCoordinates) {
  const TestTexture texture(2, 2, {kRed, kBlue, kClear, kWhite});
  EXPECT_EQ(texture.View().Texel(-5, -1), kRed);
  EXPECT_EQ(texture.View().Texel(9, 0), kBlue);
  EXPECT_EQ(texture.View().Texel(7, 7), kWhite);
  EXPECT_FALSE(TextureView{}.Valid());
  EXPECT_TRUE(texture.View().Valid());
}

TEST(ToTexelCoordinate, PutsZeroAtTheFirstTexelCentre) {
  EXPECT_EQ(ToTexelCoordinate(Centre(0, 8), 8), 0);
  EXPECT_EQ(ToTexelCoordinate(Centre(3, 8), 8), 3 * 256);
  EXPECT_EQ(ToTexelCoordinate(0.0, 8), -128);  // the left edge of texel 0
  EXPECT_EQ(ToTexelCoordinate(1.0, 8), 7 * 256 + 128);
}

TEST(ToTexelCoordinate, RoundsToTheNearestFraction) {
  EXPECT_EQ(ToTexelCoordinate(0.5 / 8 + (0.4 / 2048), 8), 0);
  EXPECT_EQ(ToTexelCoordinate(0.5 / 8 + (0.6 / 2048), 8), 1);
}

TEST(ToTexelCoordinate, SurvivesNonFiniteInput) {
  EXPECT_EQ(ToTexelCoordinate(std::numeric_limits<double>::quiet_NaN(), 8), 0);
  EXPECT_GT(ToTexelCoordinate(std::numeric_limits<double>::infinity(), 8), 0);
}

TEST(MakeTexelTap, SplitsCoordinatesIntoTexelsAndAWeight) {
  EXPECT_EQ(MakeTexelTap(Centre(2, 8), 8), (TexelTap{.first = 2, .second = 3, .weight = 0}));
  EXPECT_EQ(MakeTexelTap((2.5 + 0.25) / 8, 8), (TexelTap{.first = 2, .second = 3, .weight = 64}));
}

TEST(MakeTexelTap, ClampsBothTexelsToTheTexture) {
  EXPECT_EQ(MakeTexelTap(0.0, 8), (TexelTap{.first = 0, .second = 0, .weight = 128}));
  EXPECT_EQ(MakeTexelTap(1.0, 8), (TexelTap{.first = 7, .second = 7, .weight = 128}));
}

TEST(SampleTaps, MatchesSampleBilinear) {
  const TestTexture texture(3, 2, {kRed, kBlue, kWhite, kClear, kRed, kBlue});
  for (const double u : {0.1, 0.37, 0.5, 0.93}) {
    for (const double v : {0.2, 0.5, 0.81}) {
      EXPECT_EQ(SampleTaps(texture.View(), MakeTexelTap(u, 3), MakeTexelTap(v, 2)),
                SampleBilinear(texture.View(), u, v));
    }
  }
}

TEST(SampleBilinear, ReturnsTexelsAtTheirCentres) {
  const TestTexture texture(3, 2, {kRed, kBlue, kWhite, kClear, kRed, kBlue});
  for (int y = 0; y < 2; ++y) {
    for (int x = 0; x < 3; ++x) {
      EXPECT_EQ(SampleBilinear(texture.View(), Centre(x, 3), Centre(y, 2)),
                texture.View().Texel(x, y));
    }
  }
}

TEST(SampleBilinear, AveragesHalfwayBetweenTexels) {
  const TestTexture texture(2, 1, {{0, 0, 0, 255}, {255, 255, 255, 255}});
  EXPECT_EQ(SampleBilinear(texture.View(), 0.5, 0.5),
            (Rgba8{128, 128, 128, 255}));  // 127.5 rounds up
}

TEST(SampleBilinear, WeightsByDistance) {
  const TestTexture texture(2, 1, {{0, 0, 0, 255}, {200, 100, 40, 255}});
  // A quarter of the way from texel 0 to texel 1: weight 64 of 256.
  const double u = (0.5 + 0.25) / 2.0;
  EXPECT_EQ(SampleBilinear(texture.View(), u, 0.5), (Rgba8{50, 25, 10, 255}));
}

TEST(SampleBilinear, BlendsFourTexelsIn2D) {
  const TestTexture texture(2, 2, {{0, 0, 0, 0}, {100, 0, 0, 0}, {0, 100, 0, 0}, {0, 0, 100, 200}});
  EXPECT_EQ(SampleBilinear(texture.View(), 0.5, 0.5), (Rgba8{25, 25, 25, 50}));
}

TEST(SampleBilinear, ClampsToTheEdge) {
  const TestTexture texture(2, 1, {kRed, kBlue});
  EXPECT_EQ(SampleBilinear(texture.View(), 0.0, 0.5), kRed);
  EXPECT_EQ(SampleBilinear(texture.View(), -3.0, 0.5), kRed);
  EXPECT_EQ(SampleBilinear(texture.View(), 1.0, 0.5), kBlue);
  EXPECT_EQ(SampleBilinear(texture.View(), 7.0, 9.0), kBlue);
}

TEST(SampleBilinear, InterpolatesChannelsIndependently) {
  // Straight alpha is filtered per channel, like GL_LINEAR: colour does not dim with alpha.
  const TestTexture texture(2, 1, {{255, 255, 255, 0}, {255, 255, 255, 255}});
  EXPECT_EQ(SampleBilinear(texture.View(), 0.5, 0.5), (Rgba8{255, 255, 255, 128}));
}

TEST(SampleBilinear, SamplesAlphaTextures) {
  const std::array<std::uint8_t, 2> coverage{0, 255};
  const TextureView view{
      .pixels = coverage.data(), .width = 2, .height = 1, .format = TexelFormat::kAlpha8};
  EXPECT_EQ(SampleBilinear(view, 0.5, 0.5), (Rgba8{255, 255, 255, 128}));
}

}  // namespace
}  // namespace dsb::render
