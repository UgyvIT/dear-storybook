#include "panels/code_block.h"

#include <cstddef>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/image/image.h"

#include "panels/cpp_highlighter.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

constexpr int kWidth = 640;
constexpr int kHeight = 80;
constexpr float kBoxWidth = 600.0F;
// Thirty-two one-character tokens: each kind of token takes the same colour, so cut into them
// the line should look as it does whole.
constexpr std::string_view kLine = "a(b)c(d)e(f)g(h)i(j)k(l)m(n)o(p)";

// The rightmost column, left of the box's right edge, where the box shows anything but its
// background: the end of the drawn line.
int InkEnd(const Image& image) {
  const int edge = static_cast<int>(kBoxWidth) - 8;
  int end = -1;
  for (int y = 0; y < image.Height(); ++y) {
    const Rgba8 background = image.At(edge, y);
    for (int x = 0; x < edge; ++x) {
      if (image.At(x, y) != background) {
        end = x > end ? x : end;
      }
    }
  }
  return end;
}

// Where the line ends when drawn in `pieces` tokens of `length` characters each.
int InkEndInTokens(std::size_t length) {
  std::vector<Token> tokens;
  for (std::size_t begin = 0; begin < kLine.size(); begin += length) {
    tokens.push_back({.begin = begin, .length = length, .kind = TokenClass::kPlain});
  }
  UiHarness ui(ChromeTheme::kDark, kWidth, kHeight);
  ui.Frames([&] { CodeBlock(ui.Get(), "##code", kLine, tokens, {.width = kBoxWidth}); });
  return InkEnd(ui.Render());
}

// Each token used to move the pen on by its width rounded up to a whole pixel: a line of many
// short tokens ran on past the width measured for it, and could be cut off at the box's end.
TEST(CodeBlock, DrawsALineCutIntoTokensAsWideAsAWholeOne) {
  const int whole = InkEndInTokens(kLine.size());
  ASSERT_GT(whole, 0);
  EXPECT_NEAR(InkEndInTokens(1), whole, 1);
}

}  // namespace
}  // namespace dsb::app_ui
