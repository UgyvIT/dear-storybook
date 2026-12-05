#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/assets/icons_lucide.h"

#include "support/scripted_input.h"
#include "ui_harness.h"
#include "widgets/empty_state.h"
#include "widgets/search_box.h"
#include "widgets/splitter.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::ScriptedInput;
using testing::UiHarness;

ImVec2 ItemCentre() {
  const ImVec2 min = ImGui::GetItemRectMin();
  const ImVec2 max = ImGui::GetItemRectMax();
  return {(min.x + max.x) * 0.5F, (min.y + max.y) * 0.5F};
}

class SearchBoxTest : public ::testing::Test {
 protected:
  SearchBoxTest()
      : input_(ui_.Fixture(), UiHarness::InPanel([this] {
                 changes_ += SearchBox(ui_.Get(), "search", text_,
                                       {.hint = "Search stories", .keys = "/", .focus = focus_})
                                 ? 1
                                 : 0;
                 focus_ = false;
                 field_ = ImGui::GetItemRectMin();
               })) {
    input_.Frames(2);
  }

  // The request activates the field a frame later, and ImGui reports text input the frame
  // after that.
  void Focus() {
    focus_ = true;
    input_.Frames(3);
  }

  UiHarness ui_;
  std::string text_;
  int changes_ = 0;
  bool focus_ = false;
  ImVec2 field_;
  ScriptedInput input_;
};

TEST_F(SearchBoxTest, TakesFocusWhenAskedAndReportsTyping) {
  Focus();
  EXPECT_TRUE(input_.IsEditingText());
  input_.Type("badge");
  EXPECT_EQ(text_, "badge");
  EXPECT_GT(changes_, 0);
}

TEST_F(SearchBoxTest, EscapeClearsTheTextThenReleasesTheFocus) {
  Focus();
  input_.Type("badge");
  input_.Press(ImGuiKey_Escape);
  EXPECT_EQ(text_, "");
  EXPECT_TRUE(input_.IsEditingText());
  input_.Press(ImGuiKey_Escape);
  EXPECT_FALSE(input_.IsEditingText());
}

TEST_F(SearchBoxTest, ClearsWithItsButton) {
  text_ = "badge";
  input_.Frames(2);
  // The clear button is the last item drawn, over the right end of the field.
  const ImVec2 button(ui_.Fixture().IO().DisplaySize.x - 24.0F, field_.y + 12.0F);
  const int before = changes_;
  input_.Click(button);
  EXPECT_EQ(text_, "");
  EXPECT_EQ(changes_, before + 1);
}

TEST(EmptyState, ReportsItsActionLink) {
  UiHarness ui(ChromeTheme::kDark, 320, 240);
  int clicks = 0;
  ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                        clicks += EmptyState(ui.Get(), {.icon = icons::kSearchX,
                                                        .title = "No stories match 'zebra'",
                                                        .action = "Clear search"})
                                      ? 1
                                      : 0;
                      }));
  input.Frames(2);
  input.Tab();  // the link is the only focusable item
  input.Press(ImGuiKey_Enter);
  EXPECT_EQ(clicks, 1);
}

TEST(EmptyState, CopiesItsSnippet) {
  UiHarness ui(ChromeTheme::kDark, 360, 260);
  ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                        static_cast<void>(EmptyState(
                            ui.Get(), {.title = "No stories yet", .code = "DSB_STORIES(Badge)"}));
                      }));
  input.Frames(2);
  input.Tab();  // the copy button is the only focusable item
  input.Press(ImGuiKey_Space);
  ui.Fixture().Frames([] {}, 1);
  EXPECT_STREQ(ImGui::GetClipboardText(), "DSB_STORIES(Badge)");
}

TEST(EmptyState, CentresItsContent) {
  UiHarness ui(ChromeTheme::kDark, 320, 240);
  ImVec2 claimed;
  ui.Frames([&] {
    static_cast<void>(EmptyState(ui.Get(), {.title = "Nothing here"}));
    claimed = ImGui::GetItemRectSize();
  });
  // The whole rest of the panel is claimed, so nothing else lands in the middle of it.
  EXPECT_NEAR(claimed.x, 320.0F - (2.0F * metrics::kWindowPadding), 1.0F);
  EXPECT_NEAR(claimed.y, 240.0F - (2.0F * metrics::kWindowPadding), 1.0F);
}

TEST(Splitter, ResizesWithinItsRange) {
  UiHarness ui;
  float width = 120.0F;
  int changes = 0;
  ImVec2 bar;
  ScriptedInput input(ui.Fixture(), UiHarness::InPanel([&] {
                        ImGui::Dummy(ImVec2(width, 10.0F));
                        ImGui::SameLine(0.0F, 0.0F);
                        changes += Splitter(ui.Get(), "split", SplitAxis::kVertical, width,
                                            {.min = 80.0F, .max = 200.0F}, 100.0F)
                                       ? 1
                                       : 0;
                        bar = ItemCentre();
                      }));
  input.Frames(2);
  input.Drag(bar, ImVec2(bar.x + 30.0F, bar.y));
  EXPECT_NEAR(width, 150.0F, 0.5F);
  EXPECT_GT(changes, 0);
  input.Frames(1);
  input.Drag(bar, ImVec2(bar.x + 200.0F, bar.y));
  EXPECT_EQ(width, 200.0F);
}

}  // namespace
}  // namespace dsb::app_ui
