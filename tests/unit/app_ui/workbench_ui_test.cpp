#include "workbench_ui.h"

#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/services/workbench_service.h"

#include "settings.h"
#include "support/fixture_storybook.h"
#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "support/temp_dir.h"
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

// The canvas toolbar's "State" pill sits at a fixed place in the 1280 x 800 default layout
// (see workbench_dark.png); its popup lists Hover first.
constexpr ImVec2 kStatePill(760.0F, 80.0F);
constexpr ImVec2 kHoverRow(745.0F, 106.0F);

TEST_F(WorkbenchUiTest, ForcesAStateOntoTheStoryFromTheCanvasToolbar) {
  input_.Frames(3);
  input_.Click(kStatePill);
  input_.Click(kHoverRow);
  input_.Frames(2);
  EXPECT_TRUE(workbench_.State().forced.hover);
  EXPECT_TRUE(workbench_.Story().Params().forced.hover);
}

TEST_F(WorkbenchUiTest, TogglesTheGridWithTheKeyboard) {
  input_.Frames(3);
  input_.Press(ImGuiKey_G);
  EXPECT_TRUE(workbench_.State().canvas.grid);
  input_.Press(ImGuiKey_R);
  EXPECT_FALSE(workbench_.State().canvas.rulers);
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

// Two workbench sessions, one after the other, over one settings directory.
class WorkbenchUiSettingsTest : public ::testing::Test {
 protected:
  WorkbenchUiSettingsTest()
      : ui_(ChromeTheme::kDark, 1280, 800),
        service_(stories_.Get(), nullptr, services::ProjectConfig{}) {}

  // Runs a workbench for a few frames, lets `change` act on it, and shuts it down.
  template <typename Change>
  void Session(WorkbenchOptions options, Change change) {
    options.settings_dir = settings_.Path();
    options.deterministic = true;
    WorkbenchUi workbench(service_, std::move(options));
    workbench.Setup(1.0F);
    ui_.Fixture().Frames([&] { workbench.Frame(); }, 3);
    change(workbench);
    ui_.Fixture().Frames([&] { workbench.Frame(); }, 2);
    workbench.Shutdown();
  }

  UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  dsb::testing::TempDir settings_;
};

TEST_F(WorkbenchUiSettingsTest, RemembersTheStoryThemeAndFavourites) {
  Session({}, [](WorkbenchUi& workbench) {
    workbench.State().selected_story_id = "layout-card--default";
    workbench.State().chrome_theme = ChromeTheme::kLight;
    static_cast<void>(ToggleFavourite(workbench.State(), "display-status-badge--warning"));
  });
  AppState restored;
  Session({}, [&restored](WorkbenchUi& workbench) { restored = workbench.State(); });
  EXPECT_EQ(restored.selected_story_id, "layout-card--default");
  EXPECT_EQ(restored.chrome_theme, ChromeTheme::kLight);
  EXPECT_TRUE(IsFavourite(restored, "display-status-badge--warning"));
}

TEST_F(WorkbenchUiSettingsTest, SavesTheDockLayoutAndWindowSize) {
  Session({}, [](WorkbenchUi& /*workbench*/) {});
  const Settings saved = LoadSettings(settings_.Path());
  EXPECT_NE(saved.layout_ini.find("[Docking]"), std::string::npos);
  EXPECT_EQ(saved.window_width, 1280);
  EXPECT_EQ(saved.window_height, 800);
}

TEST_F(WorkbenchUiSettingsTest, TheCommandLineWinsOverTheSavedStoryAndMode) {
  Session({}, [](WorkbenchUi& workbench) {
    workbench.State().selected_story_id = "layout-card--default";
    workbench.State().mode.theme = "light";
  });
  AppState restored;
  Session({.story = "display-status-badge--warning", .mode = Mode{}},
          [&restored](WorkbenchUi& workbench) { restored = workbench.State(); });
  EXPECT_EQ(restored.selected_story_id, "display-status-badge--warning");
  EXPECT_EQ(restored.mode.theme, "dark");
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
