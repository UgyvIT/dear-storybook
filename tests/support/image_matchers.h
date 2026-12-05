#pragma once

// GoogleTest printers and matchers for dsb::Image, so a failing image assertion says where the
// images differ instead of dumping raw bytes.
//
//     EXPECT_THAT(actual, ImageEq(expected));
//     EXPECT_THAT(diff.diff_image, HasPixel(2, 1, kRed));

#include <ostream>
#include <sstream>
#include <string>
#include <utility>

#include <gmock/gmock.h>

#include "dsb/image/image.h"

namespace dsb {

inline void PrintTo(const Rgba8& pixel, std::ostream* os) {
  *os << "rgba(" << int{pixel.r} << ", " << int{pixel.g} << ", " << int{pixel.b} << ", "
      << int{pixel.a} << ")";
}

inline void PrintTo(const Rect& rect, std::ostream* os) {
  *os << "Rect{" << rect.x << ", " << rect.y << ", " << rect.width << "x" << rect.height << "}";
}

inline void PrintTo(const Image& image, std::ostream* os) {
  *os << "Image " << image.Width() << "x" << image.Height();
}

namespace testing {

namespace detail {

inline std::string DescribePixel(const Rgba8& pixel) {
  std::ostringstream text;
  PrintTo(pixel, &text);
  return text.str();
}

class ImageEqMatcher final : public ::testing::MatcherInterface<const Image&> {
 public:
  explicit ImageEqMatcher(Image expected) : expected_(std::move(expected)) {}

  bool MatchAndExplain(const Image& actual,
                       ::testing::MatchResultListener* listener) const override {
    if (actual.Width() != expected_.Width() || actual.Height() != expected_.Height()) {
      *listener << "which is " << actual.Width() << "x" << actual.Height();
      return false;
    }
    int differing = 0;
    int first_x = 0;
    int first_y = 0;
    for (int y = 0; y < actual.Height(); ++y) {
      for (int x = 0; x < actual.Width(); ++x) {
        if (actual.At(x, y) != expected_.At(x, y) && differing++ == 0) {
          first_x = x;
          first_y = y;
        }
      }
    }
    if (differing > 0) {
      *listener << "which differs in " << differing << " pixel(s), first at (" << first_x << ", "
                << first_y << "): " << DescribePixel(actual.At(first_x, first_y)) << " instead of "
                << DescribePixel(expected_.At(first_x, first_y));
    }
    return differing == 0;
  }

  void DescribeTo(std::ostream* os) const override {
    *os << "equals the expected " << expected_.Width() << "x" << expected_.Height() << " image";
  }
  void DescribeNegationTo(std::ostream* os) const override {
    *os << "differs from the expected " << expected_.Width() << "x" << expected_.Height()
        << " image";
  }

 private:
  Image expected_;
};

class HasPixelMatcher final : public ::testing::MatcherInterface<const Image&> {
 public:
  HasPixelMatcher(int x, int y, Rgba8 colour) : x_(x), y_(y), colour_(colour) {}

  bool MatchAndExplain(const Image& image,
                       ::testing::MatchResultListener* listener) const override {
    if (!image.Bounds().Contains(x_, y_)) {
      *listener << "which is " << image.Width() << "x" << image.Height()
                << ", so the pixel is outside";
      return false;
    }
    const Rgba8 actual = image.At(x_, y_);
    *listener << "whose pixel is " << DescribePixel(actual);
    return actual == colour_;
  }

  void DescribeTo(std::ostream* os) const override {
    *os << "has pixel (" << x_ << ", " << y_ << ") = " << DescribePixel(colour_);
  }
  void DescribeNegationTo(std::ostream* os) const override {
    *os << "does not have pixel (" << x_ << ", " << y_ << ") = " << DescribePixel(colour_);
  }

 private:
  int x_;
  int y_;
  Rgba8 colour_;
};

}  // namespace detail

/// Matches an image of the same size and pixels; explains the first differing pixel.
inline ::testing::Matcher<const Image&> ImageEq(Image expected) {
  return ::testing::MakeMatcher(new detail::ImageEqMatcher(std::move(expected)));
}

/// Matches an image whose pixel (x, y) is `colour`.
inline ::testing::Matcher<const Image&> HasPixel(int x, int y, Rgba8 colour) {
  return ::testing::MakeMatcher(new detail::HasPixelMatcher(x, y, colour));
}

}  // namespace testing
}  // namespace dsb
