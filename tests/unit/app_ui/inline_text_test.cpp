#include "markdown/inline_text.h"

#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "markdown/md_document.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

// InlineText breaks lines at a tab as at a space, so a tab ends a word: a table column needs room
// for the longer word only, not for both.
TEST(MeasureInline, EndsAWordAtATab) {
  UiHarness ui;
  const InlineLook look{.font = ui.Get().fonts.regular};
  const std::vector<MdSpan> tabbed{{.text = "short\tlonger"}};
  const std::vector<MdSpan> spaced{{.text = "short longer"}};
  TextExtent with_tab;
  TextExtent with_space;
  ui.Frames([&] {
    with_tab = MeasureInline(ui.Get(), tabbed, look);
    with_space = MeasureInline(ui.Get(), spaced, look);
  });
  EXPECT_GT(with_space.word, 0.0F);
  EXPECT_FLOAT_EQ(with_tab.word, with_space.word);
}

}  // namespace
}  // namespace dsb::app_ui
