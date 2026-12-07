#include "dsb/harness/contact_sheet.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "contact_sheet_layout.h"
#include "support/expected_access.h"

namespace dsb::harness {
namespace {

constexpr int kLine = 14;  // the default font size
constexpr Rgba8 kCheckerEven{0x1C, 0x1C, 0x1C, 0xFF};
constexpr Rgba8 kCheckerOdd{0x24, 0x24, 0x24, 0xFF};

// Opaque, and every pixel different.
Image Pattern(int width, int height) {
  Image image(width, height);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      image.At(x, y) = {static_cast<std::uint8_t>(x * 40), static_cast<std::uint8_t>(y * 60), 200,
                        255};
    }
  }
  return image;
}

Image Composed(const std::vector<ContactSheetCell>& cells,
               const ContactSheetOptions& options = {}) {
  return dsb::testing::ValueOf(ComposeContactSheet(cells, options));
}

// Where the image of the first cell of a one-row sheet without a title starts.
constexpr int kImageX = kSheetPadding;
constexpr int kImageY = kSheetPadding + kLine + kCaptionGap;

TEST(ContactSheet, IsAsLargeAsItsLayout) {
  const Image image = Pattern(50, 30);
  const Image sheet = Composed({{.image = &image, .caption = "One"}});
  EXPECT_EQ(sheet.Width(), (2 * kSheetPadding) + kMinCellWidth);
  EXPECT_EQ(sheet.Height(), kImageY + 30 + kSheetPadding);
}

TEST(ContactSheet, CopiesImagesPixelForPixel) {
  const Image image = Pattern(6, 4);
  const Image sheet = Composed({{.image = &image}});
  for (int y = 0; y < image.Height(); ++y) {
    for (int x = 0; x < image.Width(); ++x) {
      EXPECT_EQ(sheet.At(kImageX + x, kImageY + y), image.At(x, y)) << x << "," << y;
    }
  }
}

TEST(ContactSheet, FramesEachImageOutsideItsPixels) {
  const Image image = Pattern(6, 4);
  const Image sheet = Composed({{.image = &image}});
  const Rgba8 background = sheet.At(1, 1);
  EXPECT_NE(sheet.At(kImageX - 1, kImageY), background);
  EXPECT_NE(sheet.At(kImageX + 6, kImageY + 3), background);
  EXPECT_EQ(sheet.At(kImageX + 7, kImageY), background);
}

TEST(ContactSheet, ShowsACheckerboardUnderTransparentPixels) {
  const Image clear(16, 16);
  const Image sheet = Composed({{.image = &clear}});
  EXPECT_EQ(sheet.At(kImageX, kImageY), kCheckerEven);
  EXPECT_EQ(sheet.At(kImageX + 8, kImageY), kCheckerOdd);
  EXPECT_EQ(sheet.At(kImageX + 8, kImageY + 8), kCheckerEven);
}

TEST(ContactSheet, DrawsAPlaceholderForAMissingImage) {
  const Image sheet = Composed({{.image = nullptr, .caption = "Missing"}});
  EXPECT_EQ(sheet.Width(), (2 * kSheetPadding) + kPlaceholderWidth);
  const Rgba8 background = sheet.At(1, 1);
  int marked = 0;
  for (int y = kImageY + 1; y < kImageY + kPlaceholderHeight - 1; ++y) {
    for (int x = kImageX + 1; x < kImageX + kPlaceholderWidth - 1; ++x) {
      marked += sheet.At(x, y) == background ? 0 : 1;
    }
  }
  EXPECT_GT(marked, 20);  // the "No image" text
}

TEST(ContactSheet, WritesTheCaptionAboveTheImage) {
  const Image image = Pattern(50, 30);
  const Image plain = Composed({{.image = &image}});
  const Image captioned = Composed({{.image = &image, .caption = "Caption"}});
  EXPECT_NE(plain, captioned);
  for (int x = 0; x < plain.Width(); ++x) {
    EXPECT_EQ(plain.At(x, kImageY + 10), captioned.At(x, kImageY + 10));
  }
}

// A title wider than the sheet is shortened as a caption is, inside the padding: it used to run
// on to the sheet's edge and be cut off there.
TEST(ContactSheet, ShortensATitleWiderThanTheSheet) {
  const Image image = Pattern(20, 10);
  const Image sheet =
      Composed({{.image = &image}}, {.title = "Controls/Inputs/Numeric/Slider with a long name"});
  const Rgba8 background = sheet.At(1, 1);
  for (int y = kSheetPadding; y < kSheetPadding + kLine; ++y) {
    for (int x = sheet.Width() - kSheetPadding; x < sheet.Width(); ++x) {
      ASSERT_EQ(sheet.At(x, y), background) << x << "," << y;
    }
  }
}

TEST(ContactSheet, DrawsTheSameSheetEveryTime) {
  const Image image = Pattern(20, 10);
  const std::vector<ContactSheetCell> cells{{.image = &image, .caption = "A"},
                                            {.image = nullptr, .caption = "B"}};
  EXPECT_EQ(Composed(cells, {.title = "Sheet"}), Composed(cells, {.title = "Sheet"}));
}

TEST(ContactSheet, FollowsTheTheme) {
  const Image image = Pattern(20, 10);
  const Image dark = Composed({{.image = &image}});
  const Image light = Composed({{.image = &image}}, {.theme = "light"});
  EXPECT_NE(dark.At(1, 1), light.At(1, 1));
}

TEST(ContactSheet, NeedsCells) {
  EXPECT_FALSE(ComposeContactSheet({}));
}

TEST(ContactSheet, RefusesNegativeColumns) {
  const Image image = Pattern(2, 2);
  const std::vector<ContactSheetCell> cells{{.image = &image}};
  EXPECT_FALSE(ComposeContactSheet(cells, {.columns = -1}));
}

TEST(ContactSheet, RefusesAnUnknownTheme) {
  const Image image = Pattern(2, 2);
  const std::vector<ContactSheetCell> cells{{.image = &image}};
  EXPECT_FALSE(ComposeContactSheet(cells, {.theme = "sepia"}));
}

TEST(ContactSheet, RefusesASheetLargerThanAnImageCanBe) {
  const Image wide(kMaxImageExtent - 100, 1);
  const std::vector<ContactSheetCell> cells{{.image = &wide}, {.image = &wide}};
  const Expected<Image> sheet = ComposeContactSheet(cells, {.columns = 2});
  ASSERT_FALSE(sheet);
  EXPECT_NE(sheet.error().message.find("more than 16384"), std::string::npos);
}

}  // namespace
}  // namespace dsb::harness
