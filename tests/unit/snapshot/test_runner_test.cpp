#include "dsb/snapshot/test_runner.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"
#include "dsb/image/diff.h"
#include "dsb/image/png.h"

#include "runner_fixture.h"
#include "support/image_matchers.h"

namespace dsb::snapshot {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kLabel = "snap-label--default";

TEST_F(RunnerTest, WritesMissingBaselinesInUpdateMode) {
  TestRunOptions options = Options(std::string(kLabel));
  options.update_baselines = true;
  const TestRunResult result = Run(options);
  ASSERT_EQ(result.Total(), 2);
  EXPECT_EQ(Case(result, kLabel, TestKind::kSmoke).status, TestStatus::kPassed);
  const TestCaseResult snapshot = Case(result, kLabel, TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kUpdated);
  EXPECT_EQ(snapshot.message, "New baseline written");
  EXPECT_EQ(snapshot.baseline_path, BaselineDir() / kLabel / "dark-normal-100.png");
  const Expected<Image> baseline = ReadPngFile(snapshot.baseline_path);
  ASSERT_TRUE(baseline);
  EXPECT_THAT(*baseline, testing::ImageEq(Rendered(kLabel)));
  EXPECT_EQ(result.passed, 1);
  EXPECT_EQ(result.updated, 1);
  EXPECT_TRUE(result.Succeeded());
}

TEST_F(RunnerTest, PassesWhenTheImageMatchesItsBaseline) {
  Record(std::string(kLabel));
  const TestRunResult result = Run(std::string(kLabel));
  const TestCaseResult snapshot = Case(result, kLabel, TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kPassed);
  EXPECT_EQ(snapshot.message, "");
  EXPECT_TRUE(snapshot.diff.identical);
  EXPECT_TRUE(snapshot.diff.diff_image.Empty());
  EXPECT_TRUE(snapshot.actual_path.empty());
  EXPECT_TRUE(snapshot.diff_path.empty());
  EXPECT_GT(snapshot.metrics.vertices, 0);
  EXPECT_FALSE(fs::exists(OutputDir()));
  EXPECT_EQ(result.passed, 2);
  EXPECT_TRUE(result.Succeeded());
}

TEST_F(RunnerTest, ReportsAMissingBaselineWithTheActualImage) {
  const TestRunResult result = Run(std::string(kLabel));
  const TestCaseResult snapshot = Case(result, kLabel, TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kMissingBaseline);
  EXPECT_EQ(snapshot.message,
            "No baseline yet: review the actual image and accept it as the baseline");
  EXPECT_EQ(snapshot.baseline_path, BaselineDir() / kLabel / "dark-normal-100.png");
  EXPECT_FALSE(fs::exists(snapshot.baseline_path));
  EXPECT_EQ(snapshot.actual_path, OutputDir() / kLabel / "dark-normal-100.actual.png");
  const Expected<Image> actual = ReadPngFile(snapshot.actual_path);
  ASSERT_TRUE(actual);
  EXPECT_THAT(*actual, testing::ImageEq(Rendered(kLabel)));
  EXPECT_TRUE(snapshot.diff_path.empty());
  EXPECT_EQ(result.missing, 1);
  EXPECT_FALSE(result.Succeeded());
}

TEST_F(RunnerTest, FailsAndWritesActualAndDiffWhenTheImageChanged) {
  Record(std::string(kLabel));
  Tamper(kLabel, kDefaultModeId, {.x = 2, .y = 2, .width = 4, .height = 3});
  const TestRunResult result = Run(std::string(kLabel));
  const TestCaseResult snapshot = Case(result, kLabel, TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kFailed);
  EXPECT_EQ(snapshot.diff.diff_pixels, 12);
  EXPECT_TRUE(snapshot.message.starts_with("12 pixels differ (")) << snapshot.message;
  EXPECT_TRUE(snapshot.message.ends_with("); 0 allowed")) << snapshot.message;
  // Written, the diff is not kept as well: a run with many changed stories would hold them all.
  EXPECT_TRUE(snapshot.diff.diff_image.Empty());
  EXPECT_EQ(snapshot.actual_path, OutputDir() / kLabel / "dark-normal-100.actual.png");
  EXPECT_EQ(snapshot.diff_path, OutputDir() / kLabel / "dark-normal-100.diff.png");
  const Expected<Image> actual = ReadPngFile(snapshot.actual_path);
  ASSERT_TRUE(actual);
  EXPECT_THAT(*actual, testing::ImageEq(Rendered(kLabel)));
  const Expected<Image> diff = ReadPngFile(snapshot.diff_path);
  ASSERT_TRUE(diff);
  const Expected<Image> baseline = ReadPngFile(snapshot.baseline_path);
  ASSERT_TRUE(baseline);
  EXPECT_THAT(*diff, testing::ImageEq(Compare(*baseline, *actual).diff_image));
  EXPECT_EQ(result.failed, 1);
  EXPECT_FALSE(result.Succeeded());
}

TEST_F(RunnerTest, ReplacesAChangedBaselineInUpdateMode) {
  Record(std::string(kLabel));
  Tamper(kLabel, kDefaultModeId, {.x = 2, .y = 2, .width = 4, .height = 3});
  TestRunOptions options = Options(std::string(kLabel));
  options.update_baselines = true;
  const TestCaseResult snapshot = Case(Run(options), kLabel, TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kUpdated);
  EXPECT_TRUE(snapshot.message.starts_with("Baseline updated: 12 pixels differ"))
      << snapshot.message;
  EXPECT_TRUE(snapshot.actual_path.empty());
  EXPECT_TRUE(fs::exists(snapshot.diff_path));
  const Expected<Image> baseline = ReadPngFile(snapshot.baseline_path);
  ASSERT_TRUE(baseline);
  EXPECT_THAT(*baseline, testing::ImageEq(Rendered(kLabel)));
}

TEST_F(RunnerTest, LeavesABaselineWithinItsToleranceAloneInUpdateMode) {
  constexpr std::string_view kTolerant = "snap-label--tolerant";
  Record(std::string(kTolerant));
  Tamper(kTolerant, kDefaultModeId, {.x = 2, .y = 2, .width = 2, .height = 2});
  const fs::path path = SnapshotStore(BaselineDir()).PathFor(kTolerant, kDefaultModeId);
  const Expected<std::vector<std::uint8_t>> before = ReadBinaryFile(path);
  TestRunOptions options = Options(std::string(kTolerant));
  options.update_baselines = true;
  const TestRunResult result = Run(options);
  EXPECT_EQ(Case(result, kTolerant, TestKind::kSnapshot).status, TestStatus::kPassed);
  EXPECT_EQ(result.updated, 0);
  const Expected<std::vector<std::uint8_t>> after = ReadBinaryFile(path);
  ASSERT_TRUE(before);
  ASSERT_TRUE(after);
  EXPECT_EQ(*after, *before);
}

TEST_F(RunnerTest, SmokeFailsOnAStoryWarning) {
  const TestCaseResult smoke =
      Case(Run("snap-label--warning"), "snap-label--warning", TestKind::kSmoke);
  EXPECT_EQ(smoke.status, TestStatus::kFailed);
  EXPECT_EQ(smoke.message, "Logged 3 warnings; the first: story: careful");
  EXPECT_EQ(smoke.metrics.warning_count, 3);
  EXPECT_EQ(smoke.logs.size(), 3U);
}

TEST_F(RunnerTest, SmokeFailsOnAnImGuiUsageError) {
  const TestCaseResult smoke =
      Case(Run("snap-label--unbalanced"), "snap-label--unbalanced", TestKind::kSmoke);
  EXPECT_EQ(smoke.status, TestStatus::kFailed);
  EXPECT_TRUE(smoke.message.starts_with("Logged 3 warnings; the first: imgui-error: "))
      << smoke.message;
}

TEST_F(RunnerTest, SmokeFailsAndTheSnapshotErrsWhenTheStoryThrows) {
  const TestRunResult result = Run("snap-label--throwing");
  const TestCaseResult smoke = Case(result, "snap-label--throwing", TestKind::kSmoke);
  EXPECT_EQ(smoke.status, TestStatus::kFailed);
  EXPECT_EQ(smoke.message, "The story failed to render: The story threw: broken");
  const TestCaseResult snapshot = Case(result, "snap-label--throwing", TestKind::kSnapshot);
  EXPECT_EQ(snapshot.status, TestStatus::kError);
  EXPECT_EQ(snapshot.message, "Not compared: the story failed to render: The story threw: broken");
  EXPECT_FALSE(fs::exists(BaselineDir()));
  EXPECT_EQ(result.failed, 1);
  EXPECT_EQ(result.errors, 1);
}

TEST_F(RunnerTest, SmokeFailsWhenTheStoryDrawsNothing) {
  const TestCaseResult smoke =
      Case(Run("snap-label--blank"), "snap-label--blank", TestKind::kSmoke);
  EXPECT_EQ(smoke.status, TestStatus::kFailed);
  EXPECT_EQ(smoke.message, "The story drew nothing");
}

TEST_F(RunnerTest, SelectsStoriesByIdOrPath) {
  auto stories = [this](std::string filter) {
    std::vector<std::string> ids;
    for (const TestCaseResult& c : Run(std::move(filter)).cases) {
      if (c.kind == TestKind::kSmoke) {
        ids.push_back(c.story_id);
      }
    }
    return ids;
  };
  EXPECT_EQ(stories("snap-badge--*"), std::vector<std::string>{"snap-badge--default"});
  EXPECT_EQ(stories("Snap/Label/Default,snap/badge/*"),
            (std::vector<std::string>{"snap-badge--default", "snap-label--default"}));
  EXPECT_EQ(stories("*--warn*"), std::vector<std::string>{"snap-label--warning"});
  EXPECT_TRUE(stories("nothing-matches").empty());
}

TEST_F(RunnerTest, SucceedsWithoutCasesWhenNothingMatches) {
  const TestRunResult result = Run("nothing-matches");
  EXPECT_EQ(result.Total(), 0);
  EXPECT_TRUE(result.Succeeded());
  EXPECT_FALSE(result.stopped_early);
}

}  // namespace
}  // namespace dsb::snapshot
