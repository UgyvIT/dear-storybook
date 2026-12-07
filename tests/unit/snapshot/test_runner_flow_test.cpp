// How a run proceeds: case order, progress callbacks, fail-fast and the selected kinds.

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/core/mode_parser.h"
#include "dsb/snapshot/test_runner.h"

#include "runner_fixture.h"

namespace dsb::snapshot {
namespace {

namespace fs = std::filesystem;

// "story-id mode-id kind" for each case, in run order.
std::vector<std::string> Sequence(const TestRunResult& result) {
  std::vector<std::string> sequence;
  sequence.reserve(result.cases.size());
  for (const TestCaseResult& c : result.cases) {
    sequence.push_back(c.story_id + " " + c.mode_id + " " + std::string(TestKindName(c.kind)));
  }
  return sequence;
}

std::vector<TestKind> Kinds(const TestRunResult& result) {
  std::vector<TestKind> kinds;
  kinds.reserve(result.cases.size());
  for (const TestCaseResult& c : result.cases) {
    kinds.push_back(c.kind);
  }
  return kinds;
}

TEST_F(RunnerTest, RunsStoriesInRegistryOrderThenModesThenKinds) {
  TestRunOptions options = Options("snap-label--default,snap-badge--default");
  options.modes = {Mode{}, Mode{.theme = "light"}};
  options.kinds = {TestKind::kSnapshot, TestKind::kSmoke};
  const std::vector<std::string> expected{"snap-badge--default dark-normal-100 snapshot",
                                          "snap-badge--default dark-normal-100 smoke",
                                          "snap-badge--default light-normal-100 snapshot",
                                          "snap-badge--default light-normal-100 smoke",
                                          "snap-label--default dark-normal-100 snapshot",
                                          "snap-label--default dark-normal-100 smoke",
                                          "snap-label--default light-normal-100 snapshot",
                                          "snap-label--default light-normal-100 smoke"};
  EXPECT_EQ(Sequence(Run(options)), expected);
}

TEST_F(RunnerTest, GivesTheSameCasesOnEveryRun) {
  Record("snap-badge--default,snap-label--default");
  const TestRunResult first = Run("snap-*");
  const TestRunResult second = Run("snap-*");
  EXPECT_EQ(Sequence(first), Sequence(second));
  ASSERT_EQ(first.Total(), second.Total());
  for (int i = 0; i < first.Total(); ++i) {
    const auto index = static_cast<std::size_t>(i);
    EXPECT_EQ(first.cases[index].status, second.cases[index].status) << i;
    EXPECT_EQ(first.cases[index].message, second.cases[index].message) << i;
  }
}

TEST_F(RunnerTest, ReportsEachCaseAsItFinishes) {
  std::vector<std::string> seen;
  const TestRunResult result =
      Runner().Run(Options("snap-label--default,snap-label--blank"), [&](const TestCaseResult& c) {
        seen.push_back(c.story_id + " " + c.mode_id + " " + std::string(TestKindName(c.kind)));
      });
  EXPECT_EQ(seen.size(), 4U);
  EXPECT_EQ(seen, Sequence(result));
}

TEST_F(RunnerTest, StopsAtTheFirstProblemWhenFailingFast) {
  TestRunOptions options = Options("snap-*");
  options.fail_fast = true;
  const TestRunResult result = Run(options);
  const std::vector<std::string> expected{"snap-badge--default dark-normal-100 smoke",
                                          "snap-badge--default dark-normal-100 snapshot"};
  EXPECT_EQ(Sequence(result), expected);
  EXPECT_EQ(result.cases.back().status, TestStatus::kMissingBaseline);
  EXPECT_TRUE(result.stopped_early);
  EXPECT_EQ(result.missing, 1);
}

TEST_F(RunnerTest, StopsWithinAStoryWhenFailingFast) {
  TestRunOptions options = Options("snap-label--throwing,snap-label--blank");
  options.fail_fast = true;
  const TestRunResult result = Run(options);
  ASSERT_EQ(result.Total(), 1);
  EXPECT_EQ(result.cases.front().kind, TestKind::kSmoke);
  EXPECT_TRUE(result.stopped_early);
}

TEST_F(RunnerTest, RunsEverythingWhenFailingFastFindsNoProblem) {
  Record("snap-badge--default,snap-label--default");
  TestRunOptions options = Options("snap-badge--default,snap-label--default");
  options.fail_fast = true;
  const TestRunResult result = Run(options);
  EXPECT_EQ(result.Total(), 4);
  EXPECT_FALSE(result.stopped_early);
}

TEST_F(RunnerTest, DoesNotCountTheLastCaseAsStoppingEarly) {
  TestRunOptions options = Options("snap-label--blank");
  options.kinds = {TestKind::kSmoke};
  options.fail_fast = true;
  const TestRunResult result = Run(options);
  ASSERT_EQ(result.Total(), 1);
  EXPECT_FALSE(result.Succeeded());
  EXPECT_FALSE(result.stopped_early);
}

TEST_F(RunnerTest, RunsOnlyTheSelectedKinds) {
  TestRunOptions options = Options("snap-label--default");
  options.kinds = {TestKind::kSmoke};
  EXPECT_EQ(Kinds(Run(options)), std::vector<TestKind>{TestKind::kSmoke});
  EXPECT_FALSE(fs::exists(BaselineDir()));
  EXPECT_FALSE(fs::exists(OutputDir()));

  options.kinds = {TestKind::kSnapshot};
  EXPECT_EQ(Kinds(Run(options)), std::vector<TestKind>{TestKind::kSnapshot});
}

TEST_F(RunnerTest, RunsAKindListedTwiceOnce) {
  TestRunOptions options = Options("snap-label--default");
  options.kinds = {TestKind::kSmoke, TestKind::kSmoke, TestKind::kSnapshot, TestKind::kSmoke};
  EXPECT_EQ(Kinds(Run(options)), (std::vector<TestKind>{TestKind::kSmoke, TestKind::kSnapshot}));
}

TEST_F(RunnerTest, RunsNothingWithoutKinds) {
  TestRunOptions options = Options("snap-*");
  options.kinds = {};
  EXPECT_EQ(Run(options).Total(), 0);
}

TEST_F(RunnerTest, ChargesTheRenderToTheFirstKind) {
  const TestRunResult result = Run(std::string("snap-label--default"));
  ASSERT_EQ(result.Total(), 2);
  EXPECT_GT(result.cases[0].duration_ms, 0.0);
  EXPECT_GE(result.cases[1].duration_ms, 0.0);
  EXPECT_GE(result.duration_ms, result.cases[0].duration_ms + result.cases[1].duration_ms);
}

TEST_F(RunnerTest, CountsEveryStatus) {
  Record("snap-badge--default");
  TestRunOptions options = Options("snap-*");
  options.modes = {Mode{}, Mode{.theme = "sepia"}};
  const TestRunResult result = Run(options);
  EXPECT_EQ(result.passed + result.failed + result.missing + result.updated + result.skipped
                + result.errors,
            result.Total());
  EXPECT_GT(result.passed, 0);
  EXPECT_GT(result.failed, 0);
  EXPECT_GT(result.missing, 0);
  EXPECT_GT(result.skipped, 0);
  EXPECT_GT(result.errors, 0);
  EXPECT_FALSE(result.Succeeded());
}

}  // namespace
}  // namespace dsb::snapshot
