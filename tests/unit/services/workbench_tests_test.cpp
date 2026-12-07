#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/services/workbench_service.h"
#include "dsb/snapshot/snapshot_store.h"

#include "support/fixture_storybook.h"
#include "support/temp_dir.h"

namespace dsb::services {
namespace {

using snapshot::TestCaseResult;
using snapshot::TestKind;
using snapshot::TestRunResult;
using snapshot::TestStatus;

// "story mode-id kind" of every case, in run order.
std::vector<std::string> Cases(const TestRunResult& result) {
  std::vector<std::string> cases;
  cases.reserve(result.cases.size());
  for (const TestCaseResult& test : result.cases) {
    cases.push_back(test.story_id + " " + test.mode_id + " "
                    + std::string(snapshot::TestKindName(test.kind)));
  }
  return cases;
}

class WorkbenchTestsTest : public ::testing::Test {
 protected:
  WorkbenchTestsTest() : service_(stories_.Get(), nullptr, Config(temp_.Path())) {}

  static ProjectConfig Config(const std::filesystem::path& root) {
    ProjectConfig config;
    config.snapshot_dir = root / "snapshots";
    config.output_dir = root / "out";
    config.default_modes = {"dark", "light"};
    return config;
  }

  // The run; the test fails if the params are refused.
  [[nodiscard]] TestRunResult Run(const TestParams& params) const {
    Expected<TestRunResult> result = service_.RunTests(params);
    if (!result) {
      ADD_FAILURE() << result.error().ToString();
      return {};
    }
    return std::move(result).value();
  }

  dsb::testing::TempDir temp_;
  dsb::testing::FixtureStorybook stories_;
  WorkbenchService service_;
};

TEST_F(WorkbenchTestsTest, TestsEveryStoryInItsModes) {
  const TestRunResult result = Run({.filter = "display-*", .kinds = {TestKind::kSmoke}});
  EXPECT_EQ(Cases(result),
            (std::vector<std::string>{
                "display-status-badge--default dark-normal-100 smoke",
                "display-status-badge--default light-normal-100 smoke",
                "display-status-badge--warning dark-normal-100 smoke",
                "display-status-badge--warning light-normal-100 smoke",
                "display-status-badge--long-text dark-normal-100 smoke",  // its own modes
                "display-status-badge--long-text light-compact-100 smoke"}));
}

TEST_F(WorkbenchTestsTest, AppliesModesAskedForToEveryStory) {
  const TestRunResult result = Run({.filter = "*long-text",
                                    .modes = {"light"},
                                    .axes = {.scales = "100,150"},
                                    .kinds = {TestKind::kSmoke}});
  EXPECT_EQ(Cases(result),
            (std::vector<std::string>{"display-status-badge--long-text light-normal-100 smoke",
                                      "display-status-badge--long-text light-normal-150 smoke"}));
}

TEST_F(WorkbenchTestsTest, FailsSmokeForWarningsAndRenderFailures) {
  const TestRunResult result = Run({.filter = "*long-text,layout-*",
                                    .modes = {"dark"},
                                    .axes = {.scales = "100,200"},
                                    .kinds = {TestKind::kSmoke}});
  ASSERT_EQ(result.cases.size(), 4U);
  EXPECT_EQ(result.cases[0].status, TestStatus::kFailed);  // the story logs a warning
  EXPECT_EQ(result.cases[2].status, TestStatus::kPassed);  // the card at 100 %
  EXPECT_EQ(result.cases[3].status, TestStatus::kFailed);  // the card throws at 200 %
  EXPECT_FALSE(result.Succeeded());
}

TEST_F(WorkbenchTestsTest, MissesBaselinesUntilTheyAreAccepted) {
  const TestParams params{.filter = "layout-*", .kinds = {TestKind::kSnapshot}};
  const TestRunResult first = Run(params);
  EXPECT_EQ(first.missing, 2);
  EXPECT_FALSE(first.Succeeded());
  EXPECT_TRUE(std::filesystem::exists(temp_.Path() / "out" / "layout-card--default"
                                      / "dark-normal-100.actual.png"));
  TestParams update = params;
  update.update_baselines = true;
  EXPECT_EQ(Run(update).updated, 2);
  const TestRunResult again = Run(params);
  EXPECT_EQ(again.passed, 2);
  EXPECT_TRUE(again.Succeeded());
}

TEST_F(WorkbenchTestsTest, WritesEvidenceWhereAsked) {
  const std::filesystem::path out = temp_.Path() / "elsewhere";
  const TestRunResult result = Run(
      {.filter = "layout-*", .modes = {"dark"}, .kinds = {TestKind::kSnapshot}, .output_dir = out});
  ASSERT_EQ(result.cases.size(), 1U);
  EXPECT_EQ(result.cases[0].actual_path,
            out / "layout-card--default" / "dark-normal-100.actual.png");
}

TEST_F(WorkbenchTestsTest, ReportsEachCaseAsItFinishes) {
  std::vector<std::string> seen;
  const Expected<TestRunResult> result =
      service_.RunTests({.filter = "layout-*", .kinds = {TestKind::kSmoke}},
                        [&seen](const TestCaseResult& test) { seen.push_back(test.mode_id); });
  ASSERT_TRUE(result) << result.error().ToString();
  EXPECT_EQ(seen, (std::vector<std::string>{"dark-normal-100", "light-normal-100"}));
}

TEST_F(WorkbenchTestsTest, StopsAtTheFirstProblemWhenAsked) {
  const TestRunResult result =
      Run({.filter = "*long-text,layout-*", .kinds = {TestKind::kSmoke}, .fail_fast = true});
  EXPECT_TRUE(result.stopped_early);
  EXPECT_EQ(result.cases.size(), 1U);
}

TEST_F(WorkbenchTestsTest, RefusesAFilterThatMatchesNothing) {
  const Expected<TestRunResult> result = service_.RunTests({.filter = "Forms/*"});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kNotFound);
  EXPECT_EQ(result.error().context, "Forms/*");
}

TEST_F(WorkbenchTestsTest, RefusesAnInvalidModeExpression) {
  const Expected<TestRunResult> result = service_.RunTests({.modes = {"dark,sepia"}});
  ASSERT_FALSE(result);
  EXPECT_NE(result.error().message.find("sepia"), std::string::npos) << result.error().message;
}

// A storybook whose story files were left out of its build has nothing to test, which used to
// pass as a run of 0 cases.
TEST(WorkbenchTests, RefusesAStorybookWithoutStories) {
  const Registry registry;
  const WorkbenchService service(registry, nullptr, ProjectConfig{});
  const Expected<TestRunResult> result = service.RunTests({});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kNotFound);
}

// Blank expressions, such as --modes "$MODES" with MODES unset, used to set each story's own
// modes aside for the default mode alone; so did one of commas only, which name no mode either.
TEST_F(WorkbenchTestsTest, RefusesModeExpressionsThatAreAllBlank) {
  for (const std::vector<std::string>& modes :
       {std::vector<std::string>{""}, std::vector<std::string>{" ", ";"},
        std::vector<std::string>{",", " , ; "}}) {
    const Expected<TestRunResult> result = service_.RunTests({.modes = modes});
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, ErrorCode::kInvalidArgument);
    EXPECT_EQ(result.error().context, "modes");
  }
}

// A blank axis list beside them names no mode either, so it cannot make them pass.
TEST_F(WorkbenchTestsTest, RefusesBlankModeExpressionsBesideABlankAxisList) {
  const Expected<TestRunResult> result =
      service_.RunTests({.modes = {" "}, .axes = {.themes = " , "}});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().context, "modes");
}

}  // namespace
}  // namespace dsb::services
