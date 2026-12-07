#include <filesystem>
#include <utility>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/app_ui/workbench.h"
#include "dsb/base/file_io.h"
#include "dsb/base/json.h"
#include "dsb/services/workbench_service.h"

#include "settings.h"
#include "support/fixture_storybook.h"
#include "support/temp_dir.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

// The handle the front ends hold, over the fixture storybook in a 1280 x 800 window, with its
// settings in a directory of its own.
class WorkbenchHandleTest : public ::testing::Test {
 protected:
  WorkbenchHandleTest()
      : ui_(ChromeTheme::kDark, 1280, 800),
        service_(stories_.Get(), nullptr, services::ProjectConfig{}) {}

  void Frames(Workbench& workbench, int frames) {
    ui_.Fixture().Frames([&workbench] { workbench.Frame(); }, frames);
  }

  testing::UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  dsb::testing::TempDir settings_;
};

TEST_F(WorkbenchHandleTest, DrawsAndReportsThroughAMovedHandle) {
  Workbench made(service_, {.story = "display-status-badge--warning",
                            .deterministic = true,
                            .settings_dir = settings_.Path()});
  Workbench workbench = std::move(made);
  workbench.Setup(1.0F);
  Frames(workbench, 3);
  const Json state = Json::parse(workbench.StateJson());
  EXPECT_EQ(state.at("layout"), "desktop");
  EXPECT_EQ(state.at("story"), "display-status-badge--warning");
  EXPECT_FALSE(workbench.WantsKeyboard());
  workbench.Shutdown();
}

// A running story animates; a finger that tapped sizes the workbench for touch once it lifted.
TEST_F(WorkbenchHandleTest, AnimatesTheStoryAndTakesAFinger) {
  Workbench workbench(service_, {.deterministic = true});
  workbench.Setup(1.0F);
  Frames(workbench, 3);
  EXPECT_TRUE(workbench.WantsContinuousFrames());
  using Phase = TouchPoint::Phase;
  workbench.Touch({.phase = Phase::kDown, .finger = 1, .x = 640.0F, .y = 400.0F, .time = 1.0});
  Frames(workbench, 1);
  workbench.Touch({.phase = Phase::kUp, .finger = 1, .x = 640.0F, .y = 400.0F, .time = 1.05});
  Frames(workbench, 6);
  EXPECT_TRUE(Json::parse(workbench.StateJson()).at("touch").get<bool>());
  workbench.Shutdown();
}

TEST_F(WorkbenchHandleTest, SavesTheSettingsAndTheWindowSize) {
  Workbench workbench(service_, {.deterministic = true, .settings_dir = settings_.Path()});
  workbench.Setup(1.0F);
  Frames(workbench, 3);
  EXPECT_EQ(workbench.SavedWindowSize().width, 0);  // nothing saved yet
  workbench.Save();
  EXPECT_TRUE(std::filesystem::exists(settings_.Path() / kSettingsFileName));
  EXPECT_EQ(workbench.SavedWindowSize().width, 1280);
  EXPECT_EQ(workbench.SavedWindowSize().height, 800);
  workbench.Shutdown();
}

// Settings edited by hand can hold half a size: the window then opens at its default size.
TEST_F(WorkbenchHandleTest, KnowsNoWindowSizeWithoutBothExtents) {
  ASSERT_TRUE(WriteFileAtomic(settings_.Path() / kSettingsFileName,
                              R"({"window": {"width": 1400, "height": 0}})"));
  Workbench workbench(service_, {.deterministic = true, .settings_dir = settings_.Path()});
  workbench.Setup(1.0F);
  EXPECT_EQ(workbench.SavedWindowSize().width, 0);
  EXPECT_EQ(workbench.SavedWindowSize().height, 0);
  workbench.Shutdown();
}

TEST(WorkbenchHandle, NamesTheSettingsDirectoryAfterTheProgram) {
  EXPECT_EQ(Workbench::DefaultSettingsDirectory("demo_storybook"),
            SettingsDirectory("demo_storybook"));
}

}  // namespace
}  // namespace dsb::app_ui
