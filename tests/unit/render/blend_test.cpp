#include "blend.h"

#include <cstdint>

#include <gtest/gtest.h>

#include "dsb/image/ops.h"

#include "support/image_matchers.h"

namespace dsb::render {
namespace {

constexpr Rgba8 kWhite{255, 255, 255, 255};
constexpr Rgba8 kClear{0, 0, 0, 0};

// Compile-time checks of the identities the pipeline relies on.
static_assert(MultiplyChannels(255, 255) == 255);
static_assert(MultiplyChannels(255, 0) == 0);
static_assert(Modulate(kWhite, Rgba8{12, 34, 56, 78}) == Rgba8{12, 34, 56, 78});
static_assert(BlendOver(Rgba8{9, 9, 9, 9}, Rgba8{1, 2, 3, 255}) == Rgba8{1, 2, 3, 255});

TEST(MultiplyChannels, RoundsToNearest) {
  EXPECT_EQ(MultiplyChannels(128, 128), 64);  // 64.25
  EXPECT_EQ(MultiplyChannels(200, 100), 78);  // 78.43
  EXPECT_EQ(MultiplyChannels(51, 128), 26);   // 25.6
}

TEST(MultiplyChannels, KeepsTheIdentities) {
  for (std::uint32_t value = 0; value <= 255; ++value) {
    EXPECT_EQ(MultiplyChannels(value, 255), value);
    EXPECT_EQ(MultiplyChannels(255, value), value);
    EXPECT_EQ(MultiplyChannels(value, 0), 0);
  }
}

TEST(Modulate, MultipliesEveryChannel) {
  EXPECT_EQ(Modulate({255, 128, 0, 200}, {100, 255, 255, 128}), (Rgba8{100, 128, 0, 100}));
  EXPECT_EQ(Modulate({255, 255, 255, 0}, kWhite), (Rgba8{255, 255, 255, 0}));
}

TEST(BlendOver, ReplacesWithOpaqueAndKeepsWithTransparentSources) {
  const Rgba8 target{10, 20, 30, 40};
  for (std::uint32_t c = 0; c <= 255; c += 15) {
    const auto v = static_cast<std::uint8_t>(c);
    EXPECT_EQ(BlendOver(target, {v, v, v, 255}), (Rgba8{v, v, v, 255}));
    EXPECT_EQ(BlendOver(target, {v, v, v, 0}), target);
  }
}

TEST(BlendOver, MixesByAlpha) {
  EXPECT_EQ(BlendOver({0, 0, 0, 255}, {255, 255, 255, 128}), (Rgba8{128, 128, 128, 255}));
  EXPECT_EQ(BlendOver({200, 100, 0, 255}, {0, 100, 200, 64}), (Rgba8{150, 100, 50, 255}));
}

TEST(BlendOver, KeepsAnOpaqueTargetOpaque) {
  for (std::uint32_t alpha = 0; alpha <= 255; ++alpha) {
    EXPECT_EQ(BlendOver({1, 2, 3, 255}, {9, 9, 9, static_cast<std::uint8_t>(alpha)}).a, 255);
  }
}

TEST(BlendOver, AccumulatesPremultipliedColourOnTransparentTargets) {
  const Rgba8 premultiplied = BlendOver(kClear, {200, 100, 50, 128});
  EXPECT_EQ(premultiplied, (Rgba8{100, 50, 25, 128}));
  Image image(1, 1, premultiplied);
  Unpremultiply(image);
  EXPECT_EQ(image.At(0, 0), (Rgba8{199, 100, 50, 128}));  // within one step of the source
}

TEST(BlendOver, ComposesLayersLikeTheGlBackend) {
  // Two half-transparent layers over transparent black, then the result over white, equals
  // drawing both layers directly over white (within rounding).
  const Rgba8 first{255, 0, 0, 128};
  const Rgba8 second{0, 0, 255, 128};
  const Rgba8 layered = BlendOver(BlendOver(kClear, first), second);
  const Rgba8 direct = BlendOver(BlendOver(kWhite, first), second);
  // Premultiplied "over" onto white: c + white * (1 - a).
  const auto over_white = [&](std::uint8_t c) {
    return static_cast<int>(c) + ((255 * (255 - layered.a) + 127) / 255);
  };
  EXPECT_NEAR(over_white(layered.r), direct.r, 1);
  EXPECT_NEAR(over_white(layered.g), direct.g, 1);
  EXPECT_NEAR(over_white(layered.b), direct.b, 1);
}

}  // namespace
}  // namespace dsb::render
