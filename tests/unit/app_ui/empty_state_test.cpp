#include "widgets/empty_state.h"

#include <string_view>

#include <gtest/gtest.h>

#include "dsb/image/image.h"

#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

// Inside the panel's edges, whose border is no part of the content.
constexpr int kInset = 12;

// The rows from the first to the last one with anything but the background on them, inside the
// panel's edges: how tall the drawn text is.
int InkHeight(const Image& image) {
  const Rgba8 background = image.At(kInset, kInset);
  int top = -1;
  int bottom = -1;
  for (int y = kInset; y < image.Height() - kInset; ++y) {
    for (int x = kInset; x < image.Width() - kInset; ++x) {
      if (image.At(x, y) != background) {
        top = top < 0 ? y : top;
        bottom = y;
        break;
      }
    }
  }
  return top < 0 ? 0 : bottom - top + 1;
}

int InkHeightOfBody(std::string_view body) {
  UiHarness ui(ChromeTheme::kDark, 480, 240);
  ui.Frames([&] { static_cast<void>(EmptyState(ui.Get(), {.title = {}, .body = body})); });
  return InkHeight(ui.Render());
}

// The blank line between two paragraphs is measured as a line, and was drawn as none: the
// second paragraph closed up under the first, and the gap fell below it.
TEST(EmptyState, KeepsABlankLineBetweenParagraphs) {
  const int three_lines = InkHeightOfBody("First.\nThen.\nSecond.");
  ASSERT_GT(three_lines, 0);
  EXPECT_NEAR(InkHeightOfBody("First.\n\nSecond."), three_lines, 2);
}

}  // namespace
}  // namespace dsb::app_ui
