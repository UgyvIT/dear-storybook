#include "panels/actions_panel.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/harness/action_log.h"

#include "panel_scene.h"
#include "support/golden_image.h"
#include "support/scripted_input.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using harness::ActionRecord;
using testing::PanelScene;
using testing::UiHarness;

constexpr const char* kLongText = "display-status-badge--long-text";  // "measured" every frame
constexpr const char* kWarning = "display-status-badge--warning";     // no actions at all

using ActionsScene = PanelScene<ActionsPanel>;

std::size_t Shown(const ActionsScene& scene) {
  return scene.panel.Shown(*scene.host.Session()).size();
}

// Runs `frames` frames in which the story reports "measured" with `count` as its payload.
void Report(ActionsScene& scene, int count, int frames) {
  ASSERT_TRUE(scene.host.Session()->ApplyArgsJson(Json{{"count", count}}));
  scene.input.Frames(frames);
}

bool TooltipShown() {
  return std::ranges::any_of(ImGui::GetCurrentContext()->Windows, [](const ImGuiWindow* window) {
    return (static_cast<unsigned>(window->Flags) & static_cast<unsigned>(ImGuiWindowFlags_Tooltip))
               != 0U
           && window->Active;
  });
}

std::string GoldenName(std::string_view panel, ChromeTheme theme) {
  return "app_ui/" + std::string(panel) + "_" + std::string(ChromeThemeName(theme)) + ".png";
}

TEST(ActionTimeLabel, ShowsStorySecondsWithTwoDecimals) {
  EXPECT_EQ(ActionTimeLabel(0.0), "0.00s");
  EXPECT_EQ(ActionTimeLabel(1.254), "1.25s");
  EXPECT_EQ(ActionTimeLabel(125.5), "125.50s");
}

TEST(ActionsPanel, ListsEveryActionTheStoryReports) {
  ActionsScene scene(ChromeTheme::kDark, 340, 300);
  scene.Open({.story = kLongText}, 4);
  EXPECT_EQ(Shown(scene), 4U);
}

TEST(ActionsPanel, ClearHidesWhatWasReportedSoFar) {
  ActionsScene scene(ChromeTheme::kDark, 340, 300);
  scene.Open({.story = kLongText}, 5);
  scene.ticking = false;  // nothing new while the button is pressed
  scene.input.Tab();      // "Clear", the only item keyboard navigation reaches
  scene.input.Press(ImGuiKey_Space);
  EXPECT_EQ(Shown(scene), 0U);
  scene.ticking = true;
  scene.input.Frames(2);
  EXPECT_EQ(Shown(scene), 2U);  // what comes after is listed again
}

TEST(ActionsPanel, ARestartedOrReopenedStoryStartsOver) {
  ActionsScene scene(ChromeTheme::kDark, 340, 300);
  scene.Open({.story = kLongText}, 5);
  scene.panel.Clear(*scene.host.Session());
  scene.host.Restart();
  scene.input.Frames(8);
  EXPECT_EQ(Shown(scene), 8U);  // not the three after the first session's fifth
  scene.panel.Clear(*scene.host.Session());
  scene.Open({.story = kLongText}, 10);
  EXPECT_EQ(Shown(scene), 10U);
}

// A restart while the panel's tab was hidden: the story reports more than it had at the Clear
// before the panel draws again, which a count alone cannot tell from more of the same run.
TEST(ActionsPanel, ARestartWhileHiddenStartsOverToo) {
  ActionsScene scene(ChromeTheme::kDark, 340, 300);
  scene.Open({.story = kLongText}, 5);
  scene.panel.Clear(*scene.host.Session());
  scene.host.Restart();
  for (int frame = 0; frame < 8; ++frame) {
    ASSERT_TRUE(scene.host.Session()->Frame());  // the story runs on; the panel does not draw
  }
  EXPECT_EQ(Shown(scene), 8U);
}

TEST(ActionsPanel, ClearCountsTheActionsTheLogDropped) {
  ActionsScene scene(ChromeTheme::kDark, 340, 120);
  scene.Open({.story = kLongText}, 450);
  scene.panel.Clear(*scene.host.Session());
  scene.input.Frames(100);  // past ActionLog::kMaxEntries: the oldest are dropped
  ASSERT_GT(scene.host.Session()->Actions().Dropped(), 0U);
  EXPECT_EQ(Shown(scene), 100U);
}

class ActionsPanelGolden : public ::testing::TestWithParam<ChromeTheme> {};

TEST_P(ActionsPanelGolden, ListsRunsOfActionsNewestFirst) {
  ActionsScene scene(GetParam(), 340, 240);
  scene.Open({.story = kLongText}, 4);
  Report(scene, 7, 2);
  Report(scene, 3, 5);
  EXPECT_TRUE(
      dsb::testing::MatchesGoldenImage(GoldenName("actions_panel", GetParam()), scene.ui.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, ActionsPanelGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

TEST(ActionsPanel, ShowsAnEmptyStateUntilTheStoryReportsSomething) {
  ActionsScene scene(ChromeTheme::kDark, 340, 300);
  scene.Open({.story = kWarning});
  EXPECT_EQ(Shown(scene), 0U);
  EXPECT_TRUE(
      dsb::testing::MatchesGoldenImage("app_ui/actions_panel_empty_dark.png", scene.ui.Render()));
}

// Actions the fixture cannot report: no payload, a long one, repeats, a long name.
std::vector<ActionRecord> VariedActions() {
  return {
      {.name = "clicked", .payload = "", .frame = 10, .time = 0.17},
      {.name = "changed",
       .payload = R"({"value":42,"label":"Waiting for the truck from the northern warehouse"})",
       .frame = 75,
       .time = 1.25},
      {.name = "toggled", .payload = "true", .frame = 150, .time = 2.5},
      {.name = "toggled", .payload = "true", .frame = 150, .time = 2.5},
      {.name = "toggled", .payload = "true", .frame = 150, .time = 2.5},
      {.name = "selection-changed-in-the-order-table",
       .payload = R"(["A-1","B-2"])",
       .frame = 720,
       .time = 12.0},
  };
}

// The rows are 28 px high and start at the window padding; newest first.
ImVec2 RowCentre(int row) {
  return {170.0F, metrics::kWindowPadding + (28.0F * (static_cast<float>(row) + 0.5F))};
}

TEST(ActionList, ShowsACutPayloadWholeInATooltip) {
  UiHarness ui(ChromeTheme::kDark, 340, 200);
  const std::vector<ActionRecord> actions = VariedActions();
  dsb::testing::ScriptedInput input(ui.Fixture(),
                                    UiHarness::InPanel([&] { DrawActionList(ui.Get(), actions); }));
  input.MoveMouse(RowCentre(3));  // "clicked": nothing was cut
  input.Frames(60);
  EXPECT_FALSE(TooltipShown());
  input.MoveMouse(RowCentre(2));  // "changed", whose payload is cut
  input.Frames(60);
  EXPECT_TRUE(TooltipShown());
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("app_ui/action_list_dark.png", ui.Render()));
}

}  // namespace
}  // namespace dsb::app_ui
