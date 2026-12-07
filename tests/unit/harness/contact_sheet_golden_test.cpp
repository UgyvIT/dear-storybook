#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/harness/contact_sheet.h"
#include "dsb/harness/render_story.h"

#include "support/golden_image.h"
#include "test_stories.h"

namespace dsb::harness {
namespace {

// A horizontal ramp from opaque to transparent: shows the checkerboard through it.
Image Fade(int width, int height) {
  Image image(width, height);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      image.At(x, y) = {0x6C, 0x8C, 0xFF, static_cast<std::uint8_t>(255 - (x * 255 / width))};
    }
  }
  return image;
}

class ContactSheetGoldenTest : public ::testing::TestWithParam<std::string> {
 protected:
  [[nodiscard]] Image Story(std::string_view id) const {
    SessionConfig config;
    config.mode.theme = GetParam();
    const Expected<RenderOutput> output =
        RenderStory({.story = &stories_.Story(id), .config = config});
    EXPECT_TRUE(output);
    return output ? output->image : Image{};
  }

  testing::TestStories stories_;
};

// Every part of a sheet: the title, captions (one cut short), stories of different sizes, a
// transparent image over the checkerboard and the placeholder of a missing image.
TEST_P(ContactSheetGoldenTest, LaysOutAGridOfCaptionedImages) {
  const Image label = Story("test-label--default");
  const Image card = Story("test-card--default");
  const Image fade = Fade(72, 40);
  const std::vector<ContactSheetCell> cells{
      {.image = &label, .caption = "Label / Default"},
      {.image = &card, .caption = "Card / Default"},
      {.image = &fade, .caption = "Transparent"},
      {.image = nullptr, .caption = "No baseline: this story was never recorded in this mode"}};
  const Expected<Image> sheet =
      ComposeContactSheet(cells, {.title = "Contact sheet", .theme = GetParam()});
  ASSERT_TRUE(sheet) << sheet.error().message;
  EXPECT_TRUE(testing::MatchesGoldenImage("harness/contact_sheet_" + GetParam() + ".png", *sheet));
}

INSTANTIATE_TEST_SUITE_P(Themes, ContactSheetGoldenTest, ::testing::Values("dark", "light"),
                         [](const ::testing::TestParamInfo<std::string>& param_info) {
                           return param_info.param;
                         });

}  // namespace
}  // namespace dsb::harness
