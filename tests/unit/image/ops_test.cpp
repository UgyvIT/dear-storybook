#include "dsb/image/ops.h"

#include <cstdint>

#include <gtest/gtest.h>

#include "dsb/image/image.h"

namespace dsb {
namespace {

constexpr Rgba8 kWhite{255, 255, 255, 255};
constexpr Rgba8 kBlack{0, 0, 0, 255};
constexpr Rgba8 kRed{255, 0, 0, 255};
constexpr Rgba8 kClear{};

// A width x height image whose pixel (x, y) is {x, y, 0, 255}: every pixel is distinct.
Image Gradient(int width, int height) {
  Image image(width, height);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      image.At(x, y) = {static_cast<std::uint8_t>(x), static_cast<std::uint8_t>(y), 0, 255};
    }
  }
  return image;
}

TEST(Crop, CopiesTheRectangle) {
  const Image cropped = Crop(Gradient(5, 4), {1, 2, 3, 2});
  ASSERT_EQ(cropped.Width(), 3);
  ASSERT_EQ(cropped.Height(), 2);
  EXPECT_EQ(cropped.At(0, 0), (Rgba8{1, 2, 0, 255}));
  EXPECT_EQ(cropped.At(2, 1), (Rgba8{3, 3, 0, 255}));
}

TEST(Crop, ClipsToTheImage) {
  const Image cropped = Crop(Gradient(4, 4), {-2, 2, 4, 10});
  ASSERT_EQ(cropped.Width(), 2);
  ASSERT_EQ(cropped.Height(), 2);
  EXPECT_EQ(cropped.At(0, 0), (Rgba8{0, 2, 0, 255}));
}

TEST(Crop, IsEmptyOutsideTheImage) {
  EXPECT_TRUE(Crop(Gradient(4, 4), {10, 10, 2, 2}).Empty());
  EXPECT_TRUE(Crop(Gradient(4, 4), {1, 1, 0, 2}).Empty());
  EXPECT_TRUE(Crop(Image(), {0, 0, 2, 2}).Empty());
}

TEST(DownscaleToFit, ReturnsImagesThatFitUnchanged) {
  const Image image = Gradient(8, 4);
  EXPECT_EQ(DownscaleToFit(image, 8), image);
  EXPECT_EQ(DownscaleToFit(image, 100), image);
  EXPECT_EQ(DownscaleToFit(image, 0), image);  // no limit
}

TEST(DownscaleToFit, AveragesBlocks) {
  Image image(4, 2, kBlack);
  image.At(0, 0) = kWhite;
  image.At(1, 1) = kWhite;  // left block: two white, two black
  const Image scaled = DownscaleToFit(image, 2);
  ASSERT_EQ(scaled.Width(), 2);
  ASSERT_EQ(scaled.Height(), 1);
  EXPECT_EQ(scaled.At(0, 0), (Rgba8{128, 128, 128, 255}));  // 127.5 rounds up
  EXPECT_EQ(scaled.At(1, 0), kBlack);
}

TEST(DownscaleToFit, UsesTheSmallestIntegerFactor) {
  const Image scaled = DownscaleToFit(Image(1000, 300, kRed), 400);
  EXPECT_EQ(scaled.Width(), 334);  // factor 3, last column a partial block
  EXPECT_EQ(scaled.Height(), 100);
  EXPECT_EQ(scaled.At(333, 99), kRed);
}

TEST(DownscaleToFit, WeightsColourByAlpha) {
  Image image(2, 1, kClear);
  image.At(0, 0) = kWhite;  // transparent black must not darken the result
  const Image scaled = DownscaleToFit(image, 1);
  EXPECT_EQ(scaled.At(0, 0), (Rgba8{255, 255, 255, 128}));
  EXPECT_EQ(DownscaleToFit(Image(2, 2, kClear), 1).At(0, 0), kClear);
}

TEST(Blit, CopiesAtAnOffset) {
  Image target(4, 4, kBlack);
  Blit(target, Image(2, 2, kRed), 1, 2);
  EXPECT_EQ(target.At(1, 2), kRed);
  EXPECT_EQ(target.At(2, 3), kRed);
  EXPECT_EQ(target.At(0, 2), kBlack);
  EXPECT_EQ(target.At(1, 1), kBlack);
}

TEST(Blit, ClipsAtEveryEdge) {
  Image target(3, 3, kBlack);
  const Image source = Gradient(4, 4);
  Blit(target, source, -2, -1);
  EXPECT_EQ(target.At(0, 0), (Rgba8{2, 1, 0, 255}));
  EXPECT_EQ(target.At(1, 2), (Rgba8{3, 3, 0, 255}));
  EXPECT_EQ(target.At(2, 0), kBlack);  // source column 4 does not exist
  Blit(target, source, 10, 10);        // entirely outside: no change, no crash
  EXPECT_EQ(target.At(2, 2), kBlack);
}

TEST(Blit, ReplacesInsteadOfBlending) {
  Image target(1, 1, kRed);
  Blit(target, Image(1, 1, kClear), 0, 0);
  EXPECT_EQ(target.At(0, 0), kClear);
}

TEST(Fill, PaintsTheClippedRectangle) {
  Image image(3, 3, kBlack);
  Fill(image, {1, 1, 5, 5}, kRed);
  EXPECT_EQ(image.At(0, 0), kBlack);
  EXPECT_EQ(image.At(1, 1), kRed);
  EXPECT_EQ(image.At(2, 2), kRed);
  EXPECT_EQ(image.At(0, 2), kBlack);
}

TEST(Unpremultiply, RestoresStraightColour) {
  Image image(3, 1);
  image.At(0, 0) = {64, 32, 0, 128};
  image.At(1, 0) = {255, 255, 255, 255};
  image.At(2, 0) = {9, 9, 9, 0};
  Unpremultiply(image);
  EXPECT_EQ(image.At(0, 0), (Rgba8{128, 64, 0, 128}));
  EXPECT_EQ(image.At(1, 0), kWhite);
  EXPECT_EQ(image.At(2, 0), kClear);  // no colour without coverage
}

TEST(Unpremultiply, ClampsOutOfRangeChannels) {
  Image image(1, 1, {200, 10, 10, 100});  // not a valid premultiplied pixel
  Unpremultiply(image);
  EXPECT_EQ(image.At(0, 0).r, 255);
  EXPECT_EQ(image.At(0, 0).g, 26);
}

}  // namespace
}  // namespace dsb
