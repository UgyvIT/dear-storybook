#include "dsb/image/image.h"

#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace dsb {
namespace {

constexpr Rgba8 kRed{255, 0, 0, 255};
constexpr Rgba8 kBlue{0, 0, 255, 128};

TEST(Rect, ReportsEdgesAndContainment) {
  const Rect rect{2, 3, 4, 5};
  EXPECT_EQ(rect.Right(), 6);
  EXPECT_EQ(rect.Bottom(), 8);
  EXPECT_TRUE(rect.Contains(2, 3));
  EXPECT_TRUE(rect.Contains(5, 7));
  EXPECT_FALSE(rect.Contains(6, 7));  // right and bottom edges are exclusive
  EXPECT_FALSE(rect.Contains(5, 8));
  EXPECT_FALSE(rect.Contains(1, 3));
}

TEST(Rect, IsEmptyWithoutArea) {
  EXPECT_TRUE(Rect{}.Empty());
  EXPECT_TRUE((Rect{0, 0, 5, 0}.Empty()));
  EXPECT_TRUE((Rect{0, 0, -1, 4}.Empty()));
  EXPECT_FALSE((Rect{0, 0, 1, 1}.Empty()));
}

TEST(Intersect, KeepsTheOverlap) {
  EXPECT_EQ(Intersect({0, 0, 10, 10}, {5, -2, 10, 4}), (Rect{5, 0, 5, 2}));
  EXPECT_EQ(Intersect({0, 0, 10, 10}, {2, 2, 3, 3}), (Rect{2, 2, 3, 3}));
}

TEST(Intersect, IsEmptyForDisjointOrTouchingRects) {
  EXPECT_EQ(Intersect({0, 0, 4, 4}, {10, 10, 2, 2}), Rect{});
  EXPECT_EQ(Intersect({0, 0, 4, 4}, {4, 0, 2, 2}), Rect{});  // shares only an edge
}

TEST(Union, CoversBothRects) {
  EXPECT_EQ(Union({0, 0, 2, 2}, {5, 6, 1, 1}), (Rect{0, 0, 6, 7}));
  EXPECT_EQ(Union({-3, 4, 2, 2}, {0, 0, 1, 1}), (Rect{-3, 0, 4, 6}));
}

TEST(Union, IgnoresEmptyRects) {
  EXPECT_EQ(Union({}, {5, 6, 1, 1}), (Rect{5, 6, 1, 1}));
  EXPECT_EQ(Union({5, 6, 1, 1}, {100, 100, 0, 0}), (Rect{5, 6, 1, 1}));
  EXPECT_EQ(Union({}, {}), Rect{});
}

TEST(Image, DefaultsToEmpty) {
  const Image image;
  EXPECT_TRUE(image.Empty());
  EXPECT_EQ(image.Width(), 0);
  EXPECT_EQ(image.Height(), 0);
  EXPECT_TRUE(image.Bytes().empty());
}

TEST(Image, FillsEveryPixel) {
  const Image image(3, 2, kRed);
  EXPECT_FALSE(image.Empty());
  EXPECT_EQ(image.Bounds(), (Rect{0, 0, 3, 2}));
  ASSERT_EQ(image.Pixels().size(), 6U);
  for (const Rgba8 pixel : image.Pixels()) {
    EXPECT_EQ(pixel, kRed);
  }
}

TEST(Image, DefaultFillIsTransparentBlack) {
  const Image image(1, 1);
  EXPECT_EQ(image.At(0, 0), (Rgba8{0, 0, 0, 0}));
}

TEST(Image, RejectsInvalidSizes) {
  EXPECT_TRUE(Image(0, 4).Empty());
  EXPECT_TRUE(Image(4, 0).Empty());
  EXPECT_TRUE(Image(-1, 4).Empty());
  EXPECT_TRUE(Image(kMaxImageExtent + 1, 1).Empty());
  EXPECT_EQ(Image(4, 0).Width(), 0);  // no half-empty state
  EXPECT_FALSE(Image(kMaxImageExtent, 1).Empty());
}

TEST(Image, AddressesPixelsRowMajor) {
  Image image(3, 2);
  image.At(2, 1) = kBlue;
  EXPECT_EQ(image.Pixels()[5], kBlue);
  EXPECT_EQ(image.At(2, 1), kBlue);
  EXPECT_EQ(image.At(1, 1), Rgba8{});
}

TEST(Image, ExposesRgbaBytes) {
  Image image(2, 1);
  image.At(1, 0) = {10, 20, 30, 40};
  const std::span<const std::uint8_t> bytes = std::as_const(image).Bytes();
  EXPECT_EQ(std::vector<std::uint8_t>(bytes.begin(), bytes.end()),
            (std::vector<std::uint8_t>{0, 0, 0, 0, 10, 20, 30, 40}));
  image.Bytes()[0] = 99;
  EXPECT_EQ(image.At(0, 0).r, 99);
}

TEST(Image, ComparesSizeAndPixels) {
  EXPECT_EQ(Image(2, 2, kRed), Image(2, 2, kRed));
  EXPECT_NE(Image(2, 2, kRed), Image(2, 2, kBlue));
  EXPECT_NE(Image(4, 1, kRed), Image(2, 2, kRed));  // same pixel count, different shape
  EXPECT_EQ(Image(), Image(0, 3));
}

}  // namespace
}  // namespace dsb
