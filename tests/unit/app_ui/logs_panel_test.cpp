#include "panels/logs_panel.h"

#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/base/log.h"
#include "dsb/harness/log_capture.h"

#include "panel_scene.h"
#include "support/golden_image.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using harness::LogEntry;
using harness::LogSource;
using testing::PanelScene;
using testing::UiHarness;

constexpr const char* kLongText = "display-status-badge--long-text";  // warns every frame

using LogsScene = PanelScene<LogsPanel>;

LogEntry Entry(LogLevel level, LogSource source, std::string message) {
  return {.level = level, .source = source, .message = std::move(message)};
}

TEST(LogFilter, PassesTheChosenLevelAndAbove) {
  EXPECT_TRUE(Passes(LogFilter::kAll, LogLevel::kTrace));
  EXPECT_FALSE(Passes(LogFilter::kWarnings, LogLevel::kInfo));
  EXPECT_TRUE(Passes(LogFilter::kWarnings, LogLevel::kWarn));
  EXPECT_TRUE(Passes(LogFilter::kWarnings, LogLevel::kError));
  EXPECT_FALSE(Passes(LogFilter::kErrors, LogLevel::kWarn));
  EXPECT_TRUE(Passes(LogFilter::kErrors, LogLevel::kError));
}

TEST(SourceChip, NamesImGuiErrorsAndAssertsAlike) {
  EXPECT_EQ(SourceChip(LogSource::kImGuiError), "imgui");
  EXPECT_EQ(SourceChip(LogSource::kImGuiAssert), "imgui");
  EXPECT_EQ(SourceChip(LogSource::kStory), "story");
  EXPECT_EQ(SourceChip(LogSource::kHarness), "harness");
}

TEST(LogRows, GroupsRepeatsOfTheMessagesTheFilterPasses) {
  const std::vector<LogEntry> entries{
      Entry(LogLevel::kInfo, LogSource::kStory, "opened"),
      Entry(LogLevel::kWarn, LogSource::kStory, "text wraps"),
      Entry(LogLevel::kWarn, LogSource::kStory, "text wraps"),
      Entry(LogLevel::kError, LogSource::kHarness, "frame failed"),
      Entry(LogLevel::kWarn, LogSource::kStory, "text wraps"),
      Entry(LogLevel::kInfo, LogSource::kStory, "measured"),
      Entry(LogLevel::kWarn, LogSource::kStory, "text wraps"),
  };
  EXPECT_EQ(LogRows(entries, LogFilter::kAll), (std::vector<FeedRow>{{.newest = 6, .count = 1},
                                                                     {.newest = 5, .count = 1},
                                                                     {.newest = 4, .count = 1},
                                                                     {.newest = 3, .count = 1},
                                                                     {.newest = 2, .count = 2},
                                                                     {.newest = 0, .count = 1}}));
  // Without the info between them, the last two warnings are one run.
  EXPECT_EQ(LogRows(entries, LogFilter::kWarnings),
            (std::vector<FeedRow>{
                {.newest = 6, .count = 2}, {.newest = 3, .count = 1}, {.newest = 2, .count = 2}}));
  EXPECT_EQ(LogRows(entries, LogFilter::kErrors),
            (std::vector<FeedRow>{{.newest = 3, .count = 1}}));
}

TEST(LogRows, TellsMessagesApartByLevelAndSource) {
  const std::vector<LogEntry> entries{
      Entry(LogLevel::kWarn, LogSource::kStory, "same"),
      Entry(LogLevel::kError, LogSource::kStory, "same"),
      Entry(LogLevel::kError, LogSource::kHarness, "same"),
      Entry(LogLevel::kWarn, LogSource::kImGuiError, "id"),
      Entry(LogLevel::kWarn, LogSource::kImGuiAssert, "id"),  // both "imgui"
  };
  EXPECT_EQ(LogRows(entries, LogFilter::kAll).size(), 4U);
}

TEST(LogsPanel, TheLevelFilterNarrowsTheList) {
  LogsScene scene(ChromeTheme::kDark, 340, 300);
  scene.Open({.story = kLongText}, 5);
  EXPECT_EQ(LogRows(scene.host.Session()->Logs().Entries(), scene.panel.Filter()).size(), 1U);
  scene.input.Tab(3);  // All, Warnings, Errors
  scene.input.Press(ImGuiKey_Space);
  EXPECT_EQ(scene.panel.Filter(), LogFilter::kErrors);
  scene.input.Click(ImVec2(170.0F, 280.0F));  // a click hides the keyboard focus ring
  // The story only warns, so nothing is left: the panel says so under the filter.
  EXPECT_TRUE(
      dsb::testing::MatchesGoldenImage("app_ui/logs_panel_errors_dark.png", scene.ui.Render()));
  scene.panel.SetFilter(LogFilter::kWarnings);
  scene.input.Frames(1);
  EXPECT_EQ(scene.panel.Filter(), LogFilter::kWarnings);
}

class LogsPanelGolden : public ::testing::TestWithParam<ChromeTheme> {};

TEST_P(LogsPanelGolden, ListsTheStorysMessages) {
  LogsScene scene(GetParam(), 340, 240);
  scene.Open({.story = kLongText}, 5);
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage(
      "app_ui/logs_panel_" + std::string(ChromeThemeName(GetParam())) + ".png", scene.ui.Render()));
}

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

INSTANTIATE_TEST_SUITE_P(Themes, LogsPanelGolden,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

TEST(LogList, ShowsEveryLevelAndSource) {
  UiHarness ui(ChromeTheme::kDark, 340, 320);
  const std::vector<LogEntry> entries{
      Entry(LogLevel::kTrace, LogSource::kHarness, "frame 1 started"),
      Entry(LogLevel::kDebug, LogSource::kHarness, "atlas rebuilt at 14 px"),
      Entry(LogLevel::kInfo, LogSource::kStory, "loaded 12 orders"),
      Entry(LogLevel::kWarn, LogSource::kImGuiError,
            "Missing PopID() in window 'Story': the ID stack is one deeper at the end of the "
            "frame than at its start"),
      Entry(LogLevel::kWarn, LogSource::kStory, "text wraps"),
      Entry(LogLevel::kWarn, LogSource::kStory, "text wraps"),
      Entry(LogLevel::kError, LogSource::kImGuiAssert, "IM_ASSERT(g.CurrentWindow) failed"),
  };
  const std::vector<FeedRow> rows = LogRows(entries, LogFilter::kAll);
  ui.Frames([&] { DrawLogList(ui.Get(), entries, rows); });
  EXPECT_TRUE(dsb::testing::MatchesGoldenImage("app_ui/log_list_dark.png", ui.Render()));
}

}  // namespace
}  // namespace dsb::app_ui
