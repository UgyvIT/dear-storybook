#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "compact_fixture.h"
#include "mode_choices.h"
#include "support/scripted_input.h"

namespace dsb::app_ui {
namespace {

constexpr int kModeButton = 0;
constexpr int kRestartButton = 1;
constexpr int kPaletteButton = 2;

class CompactTopBarTest : public CompactShellTest {
 protected:
  void OpenModeSheet() {
    input_.Click(TopBarButton(kModeButton));
    input_.Frames(2);
  }

  // How many values the sheet's story rows offer: Tab passes one item per value.
  [[nodiscard]] int StoryValues() {
    const ModeSpace& space = workbench_.App().service->Modes();
    std::size_t values = space.backgrounds.size();
    for (const ModeChoice& choice : ModeChoices(space, workbench_.State().mode)) {
      values += choice.names.size();
    }
    return static_cast<int>(values);
  }

  // The focused item's rectangle in the sheet's content, wherever the sheet has scrolled to.
  [[nodiscard]] static ImRect FocusedInSheet() {
    const ImGuiContext& g = *ImGui::GetCurrentContext();
    return g.NavWindow->NavRectRel[static_cast<int>(g.NavLayer)];
  }

  // Tabs to the sheet's item `index`, counted from 1, and activates it.
  void Activate(int index) {
    input_.Tab(index);
    input_.Press(ImGuiKey_Enter);
  }
};

TEST_F(CompactTopBarTest, TakesTheToolbarsPlace) {
  input_.Frames(3);
  const ImGuiWindow* bar = ImGui::FindWindowByName("##toolbar");
  ASSERT_NE(bar, nullptr);
  EXPECT_FLOAT_EQ(bar->Size.y, 48.0F);
  const TopBarLayout layout = TopBar();
  EXPECT_GE(layout.button, 40.0F);
  EXPECT_LT(layout.title_max.x, layout.buttons[0].x);
}

TEST_F(CompactTopBarTest, TheStoryNameShowsTheStoryList) {
  input_.Frames(3);
  const TopBarLayout layout = TopBar();
  input_.Click(ImVec2((layout.title_min.x + layout.title_max.x) * 0.5F,
                      (layout.title_min.y + layout.title_max.y) * 0.5F));
  EXPECT_EQ(workbench_.State().compact_view, "sidebar");
}

TEST_F(CompactTopBarTest, ThePaletteButtonOpensTheCommandPalette) {
  input_.Frames(3);
  input_.Click(TopBarButton(kPaletteButton));
  input_.Frames(2);
  EXPECT_TRUE(Shown("##command-palette"));
}

TEST_F(CompactTopBarTest, TheRestartButtonIsOffWhileNoStoryRuns) {
  workbench_.State().selected_story_id = "display-status-badge--missing";
  input_.Frames(3);
  ASSERT_EQ(workbench_.App().story->Session(), nullptr);
  input_.MoveMouse(TopBarButton(kRestartButton));
  input_.Frames(2);
  EXPECT_TRUE(ImGui::GetCurrentContext()->HoveredIdIsDisabled) << "as on the desktop toolbar";

  workbench_.State().selected_story_id = "display-status-badge--warning";
  input_.Frames(3);
  ASSERT_NE(workbench_.App().story->Session(), nullptr);
  EXPECT_NE(ImGui::GetHoveredID(), 0U);
  EXPECT_FALSE(ImGui::GetCurrentContext()->HoveredIdIsDisabled);
}

TEST_F(CompactTopBarTest, TheRestartButtonStartsTheStoryOver) {
  workbench_.State().selected_story_id = "display-status-badge--warning";
  input_.Frames(3);
  ASSERT_NE(workbench_.App().story->Session(), nullptr);
  const std::uint64_t generation = workbench_.App().story->Generation();
  input_.Click(TopBarButton(kRestartButton));
  EXPECT_EQ(workbench_.App().story->Generation(), generation + 1);
}

TEST_F(CompactTopBarTest, TheModeSheetPicksTheStorysMode) {
  input_.Frames(3);
  OpenModeSheet();
  EXPECT_TRUE(Shown("##mode-sheet"));
  Activate(2);  // Theme: light
  EXPECT_EQ(workbench_.State().mode.theme, "light");
  input_.Frames(2);
  EXPECT_TRUE(Shown("##mode-sheet"));  // open for the next change
  input_.Click(ImVec2(200.0F, 120.0F));
  input_.Frames(2);
  EXPECT_FALSE(Shown("##mode-sheet"));
}

TEST_F(CompactTopBarTest, AChoiceTooWideForTheSheetListsItsValues) {
  workbench_.State().ui_scale_percent = 200;  // half the room: five viewports no longer fit a row
  input_.Frames(3);
  OpenModeSheet();
  int before = 0;  // the values of the rows above the viewport's
  for (const ModeChoice& choice :
       ModeChoices(workbench_.App().service->Modes(), workbench_.State().mode)) {
    if (choice.axis == ModeAxis::kViewport) {
      break;
    }
    before += static_cast<int>(choice.names.size());
  }
  input_.Tab(before + 2);  // auto, phone
  const dsb::testing::ItemRect phone = input_.FocusedRect();
  input_.Tab(1);
  const dsb::testing::ItemRect tablet = input_.FocusedRect();
  // One under another, each across the sheet (which scrolls to the focused row).
  EXPECT_FLOAT_EQ(tablet.min.x, phone.min.x);
  EXPECT_GT(phone.max.x - phone.min.x, 0.5F * static_cast<float>(kPhoneWidth));
  input_.Press(ImGuiKey_Enter);
  EXPECT_EQ(workbench_.State().mode.viewport.preset, "tablet");
}

// A list's rows touch, but the last keeps the spacing any control has below it: the next row
// sits as far below a list as below segments.
TEST_F(CompactTopBarTest, LeavesTheSameGapBelowAListAsBelowSegments) {
  workbench_.State().ui_scale_percent = 200;  // the viewports become a list, as above
  input_.Frames(3);
  OpenModeSheet();
  const std::vector<ModeChoice> choices =
      ModeChoices(workbench_.App().service->Modes(), workbench_.State().mode);
  ASSERT_EQ(choices.front().axis, ModeAxis::kTheme);
  ASSERT_EQ(choices.back().axis, ModeAxis::kViewport);
  const int themes = static_cast<int>(choices.front().names.size());
  input_.Tab(1);
  const ImRect first_theme = FocusedInSheet();
  input_.Tab(themes - 1);
  const ImRect last_theme = FocusedInSheet();
  ASSERT_EQ(last_theme.Min.y, first_theme.Min.y) << "the themes are segments in one row";
  input_.Tab(1);
  const float below_segments = FocusedInSheet().Min.y - last_theme.Max.y;
  int values = 0;  // up to the last viewport
  for (const ModeChoice& choice : choices) {
    values += static_cast<int>(choice.names.size());
  }
  input_.Tab(values - themes - 1);
  const ImRect last_viewport = FocusedInSheet();
  input_.Tab(1);  // the first background
  EXPECT_EQ(FocusedInSheet().Min.y - last_viewport.Max.y, below_segments);
}

TEST_F(CompactTopBarTest, TheModeSheetPicksTheBackground) {
  input_.Frames(3);
  OpenModeSheet();
  const ModeSpace& space = workbench_.App().service->Modes();
  ASSERT_GE(space.backgrounds.size(), 2U);
  Activate(StoryValues());  // the last background
  EXPECT_EQ(workbench_.State().canvas.background, space.backgrounds.back());
}

TEST_F(CompactTopBarTest, TheModeSheetSetsUpTheWorkbench) {
  input_.Frames(3);
  OpenModeSheet();
  Activate(StoryValues() + 2);  // Appearance: light
  EXPECT_EQ(workbench_.State().chrome_theme, ChromeTheme::kLight);
  input_.Frames(2);
  Activate(2);  // from Light, past Smaller, to Larger
  EXPECT_EQ(workbench_.State().ui_scale_percent, 110);
}

TEST_F(CompactTopBarTest, ShortcutsWaitWhileASheetIsOpen) {
  input_.Frames(3);
  OpenModeSheet();
  input_.Press(ImGuiKey_Slash);  // "Search stories" would show the story list
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().compact_view, "canvas");
}

}  // namespace
}  // namespace dsb::app_ui
