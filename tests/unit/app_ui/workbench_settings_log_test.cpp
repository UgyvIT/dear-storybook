// What the workbench logs about its settings: what it cannot use, and a save that failed.

#include <filesystem>
#include <memory>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"
#include "dsb/base/log.h"
#include "dsb/services/workbench_service.h"

#include "settings.h"
#include "support/fixture_storybook.h"
#include "support/temp_dir.h"
#include "ui_harness.h"
#include "workbench_ui.h"

namespace dsb::app_ui {
namespace {

class WorkbenchSettingsLogTest : public ::testing::Test {
 protected:
  WorkbenchSettingsLogTest() : service_(stories_.Get(), nullptr, services::ProjectConfig{}) {}

  // Runs a workbench on `settings_dir` for a few frames and saves; returns what it logged.
  std::string Run(const std::filesystem::path& settings_dir) {
    std::ostringstream log;
    const ScopedLogSink sink(std::make_shared<StreamLogSink>(log));
    testing::UiHarness ui(ChromeTheme::kDark, 1280, 800);
    WorkbenchUi workbench(service_, {.deterministic = true, .settings_dir = settings_dir});
    workbench.Setup(1.0F);
    ui.Fixture().Frames([&] { workbench.Frame(); }, 3);
    workbench.Save();
    return log.str();
  }

  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  dsb::testing::TempDir dir_;
};

TEST_F(WorkbenchSettingsLogTest, LogsWhatItCannotUseInTheSettings) {
  ASSERT_TRUE(WriteFileAtomic(dir_.Path() / kSettingsFileName, R"({"canvas": {"zoom": 99}})"));
  const std::string log = Run(dir_.Path());
  EXPECT_NE(log.find("[warn] settings: "), std::string::npos) << log;
  EXPECT_NE(log.find("/canvas/zoom"), std::string::npos) << log;
}

// A settings directory that is a file: nothing can be saved in it, and the workbench says so.
TEST_F(WorkbenchSettingsLogTest, SaysWhenItCannotSaveTheSettings) {
  const std::filesystem::path file = dir_.Path() / "not-a-directory";
  ASSERT_TRUE(WriteFileAtomic(file, "x"));
  const std::string log = Run(file);
  EXPECT_NE(log.find("[warn] settings: Could not save the workbench settings: "), std::string::npos)
      << log;
}

}  // namespace
}  // namespace dsb::app_ui
