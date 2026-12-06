#include <optional>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "panels/canvas_panel.h"
#include "panels/code_panel.h"
#include "panels/controls_panel.h"
#include "panels/docs_panel.h"
#include "panels/logs_panel.h"
#include "settings.h"
#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "support/temp_dir.h"
#include "workbench_fixture.h"

namespace dsb::app_ui {
namespace {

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
  WorkbenchUiSettingsTest() : service_(stories_.Get(), nullptr, services::ProjectConfig{}) {}

  // Runs a workbench for a few frames, lets `change` act on it, and shuts it down. Each
  // session has an ImGui context of its own, as each launch of the program has.
  template <typename Change>
  void Session(WorkbenchOptions options, Change change) {
    testing::UiHarness ui(ChromeTheme::kDark, 1280, 800);
    options.settings_dir = settings_.Path();
    options.deterministic = true;
    WorkbenchUi workbench(service_, std::move(options));
    workbench.Setup(1.0F);
    ui.Fixture().Frames([&] { workbench.Frame(); }, 3);
    change(workbench);
    ui.Fixture().Frames([&] { workbench.Frame(); }, 2);
    workbench.Shutdown();
  }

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

// A page may be closed without a Shutdown, so the browser saves whenever it is hidden.
TEST_F(WorkbenchUiSettingsTest, SavesWhileItRuns) {
  testing::UiHarness ui(ChromeTheme::kDark, 1280, 800);
  WorkbenchUi workbench(service_, {.deterministic = true, .settings_dir = settings_.Path()});
  workbench.Setup(1.0F);
  ui.Fixture().Frames([&] { workbench.Frame(); }, 3);
  workbench.State().selected_story_id = "layout-card--default";
  workbench.Save();
  EXPECT_EQ(LoadSettings(settings_.Path()).selected_story_id, "layout-card--default");

  workbench.State().selected_story_id = "display-status-badge--warning";
  ui.Fixture().Frames([&] { workbench.Frame(); }, 2);
  workbench.Save();
  EXPECT_EQ(LoadSettings(settings_.Path()).selected_story_id, "display-status-badge--warning");
}

// Whether the panel's window is the showing tab of its dock node.
bool Shows(const Panel& panel);

// In the 1280 x 800 default layout the Warning story (124 x 46) fits at 100% with its corner
// at (558, 423) (see workbench_dark.png); the status bar's story path starts at (12, 788).
constexpr ImVec2 kWarningCorner(558.0F, 423.0F);
constexpr ImVec2 kStoryPath(40.0F, 788.0F);

TEST_F(WorkbenchUiTest, TheStatusBarReadsThePixelUnderThePointer) {
  workbench_.State().selected_story_id = "display-status-badge--warning";
  input_.Frames(4);
  input_.MoveMouse(ImVec2(kWarningCorner.x + 62.5F, kWarningCorner.y + 3.5F));
  input_.Frames(2);
  const std::optional<CanvasProbe> probe = workbench_.State().probe;
  EXPECT_EQ(probe.value_or(CanvasProbe{.x = -1}).x, 62);
  EXPECT_EQ(probe.value_or(CanvasProbe{.y = -1}).y, 3);
  input_.MoveMouse(ImVec2(20.0F, 400.0F));
  input_.Frames(1);
  EXPECT_FALSE(workbench_.State().probe.has_value());
}

TEST_F(WorkbenchUiTest, ClickingTheStoryPathCopiesTheStoryId) {
  input_.Frames(3);
  input_.Click(kStoryPath);
  EXPECT_STREQ(ImGui::GetClipboardText(), "display-status-badge--default");
}

TEST_F(WorkbenchUiTest, NumberKeysBringTheTabsForward) {
  input_.Frames(3);
  input_.Press(ImGuiKey_2);
  input_.Frames(2);
  EXPECT_TRUE(Shows(DocsPanel()));
  input_.Press(ImGuiKey_3);
  input_.Frames(2);
  EXPECT_TRUE(Shows(CodePanel("")));
  input_.Press(dsb::testing::WithAlt(ImGuiKey_3));
  input_.Frames(2);
  EXPECT_TRUE(Shows(LogsPanel()));
  input_.Press(ImGuiKey_1);
  input_.Frames(2);
  EXPECT_TRUE(Shows(CanvasPanel()));
}

TEST_F(WorkbenchUiTest, ShowWarningsFiltersTheLogs) {
  input_.Frames(3);
  ASSERT_TRUE(workbench_.App().commands->Run("logs.show-warnings"));
  input_.Frames(2);
  EXPECT_TRUE(Shows(LogsPanel()));
}

// Whether the panel's window is the showing tab of its dock node.
bool Shows(const Panel& panel) {
  const ImGuiWindow* window = ImGui::FindWindowByName(WindowName(panel).c_str());
  return window != nullptr && !window->Hidden;
}

TEST_F(WorkbenchUiTest, ShowsTheFirstTabOfEachGroup) {
  input_.Frames(3);
  EXPECT_TRUE(Shows(ControlsPanel()));
  EXPECT_TRUE(Shows(CanvasPanel()));
  EXPECT_FALSE(Shows(LogsPanel()));
}

// `ini` without the window settings of the panel `id`, as a layout saved before it existed.
std::string WithoutWindow(std::string ini, std::string_view id) {
  const std::size_t start = ini.find("[Window][" + std::string(id) + "]");
  if (start != std::string::npos) {
    ini.erase(start, ini.find("\n\n", start) - start + 2);
  }
  return ini;
}

// The dock node the panel's window is in; 0 when it floats or does not exist.
ImGuiID DockOf(const Panel& panel) {
  const ImGuiWindow* window = ImGui::FindWindowByName(WindowName(panel).c_str());
  return window == nullptr ? 0 : window->DockId;
}

// A layout saved before the Logs panel existed: the panel joins its group, beside Controls.
TEST_F(WorkbenchUiSettingsTest, DocksPanelsTheSavedLayoutDoesNotKnow) {
  Session({}, [](WorkbenchUi& /*workbench*/) {});
  Settings saved = LoadSettings(settings_.Path());
  const std::string without_logs = WithoutWindow(saved.layout_ini, LogsPanel().Id());
  ASSERT_NE(without_logs, saved.layout_ini);
  saved.layout_ini = without_logs;
  ASSERT_TRUE(SaveSettings(settings_.Path(), saved));
  ImGuiID logs = 0;
  ImGuiID controls = 0;
  Session({}, [&](WorkbenchUi& /*workbench*/) {
    logs = DockOf(LogsPanel());
    controls = DockOf(ControlsPanel());
  });
  EXPECT_NE(logs, 0U);
  EXPECT_EQ(logs, controls);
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
