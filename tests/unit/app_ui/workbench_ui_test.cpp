#include "workbench_ui.h"

#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"
#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::ScriptedInput;
using testing::UiHarness;

// The whole workbench over the fixture storybook, in a 1280 x 800 window.
class WorkbenchUiTest : public ::testing::TestWithParam<ChromeTheme> {
 protected:
  explicit WorkbenchUiTest(WorkbenchOptions options = {.deterministic = true})
      : ui_(ChromeTheme::kDark, 1280, 800),
        service_(stories_.Get(), nullptr, services::ProjectConfig{}),
        workbench_(service_, std::move(options)),
        input_(ui_.Fixture(), [this] { workbench_.Frame(); }) {
    workbench_.Setup(1.0F);
  }

  UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  WorkbenchUi workbench_;
  ScriptedInput input_;
};

TEST_F(WorkbenchUiTest, OpensTheFirstStoryAtStart) {
  input_.Frames(3);
  EXPECT_EQ(workbench_.State().selected_story_id, "display-status-badge--default");
  ASSERT_NE(workbench_.Story().Session(), nullptr);
  EXPECT_EQ(workbench_.State().recents.front(), "display-status-badge--default");
  EXPECT_TRUE(workbench_.WantsContinuousFrames());
}

TEST_F(WorkbenchUiTest, ReconfiguresTheStoryWhenTheModeChanges) {
  input_.Frames(3);
  workbench_.State().mode.theme = "light";
  input_.Frames(2);
  EXPECT_EQ(workbench_.Story().Session()->CurrentMode().theme, "light");
}

TEST_F(WorkbenchUiTest, OpensAnotherStoryWhenTheSelectionChanges) {
  input_.Frames(3);
  workbench_.State().selected_story_id = "display-status-badge--warning";
  input_.Frames(2);
  EXPECT_EQ(workbench_.Story().Params().story, "display-status-badge--warning");
}

TEST_F(WorkbenchUiTest, ZoomsWithTheKeyboard) {
  input_.Frames(3);
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_Equal));
  EXPECT_FALSE(workbench_.State().canvas.fit);
}

TEST_F(WorkbenchUiTest, SlashPutsTheKeyboardInTheStorySearch) {
  input_.Frames(3);
  input_.Press(ImGuiKey_Slash);
  input_.Frames(2);  // focus lands a frame later, WantTextInput a frame after that
  EXPECT_TRUE(ImGui::GetIO().WantTextInput);
}

TEST_F(WorkbenchUiTest, AltDownStepsToTheNextStory) {
  input_.Frames(3);
  input_.Press(dsb::testing::WithAlt(ImGuiKey_DownArrow));
  input_.Frames(2);
  EXPECT_EQ(workbench_.State().selected_story_id, "display-status-badge--warning");
  EXPECT_EQ(workbench_.Story().Params().story, "display-status-badge--warning");
}

class WorkbenchUiStartTest : public WorkbenchUiTest {
 protected:
  WorkbenchUiStartTest()
      : WorkbenchUiTest({.story = "display-status-badge--warning",
                         .args = Json{{"text", "From the command line"}},
                         .deterministic = true}) {}
};

TEST_F(WorkbenchUiStartTest, OpensTheStoryAndPropsItWasGiven) {
  input_.Frames(3);
  EXPECT_EQ(workbench_.Story().Params().story, "display-status-badge--warning");
  EXPECT_EQ(workbench_.Story().Params().args.at("text"), "From the command line");
}

class WorkbenchUiGolden : public WorkbenchUiTest {};

TEST_P(WorkbenchUiGolden, MatchesTheBaseline) {
  workbench_.State().chrome_theme = GetParam();
  workbench_.State().selected_story_id = "display-status-badge--warning";
  input_.Frames(4);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/workbench_" + std::string(ChromeThemeName(GetParam())) + ".png", ui_.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, WorkbenchUiGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
