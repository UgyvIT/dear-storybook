#include "test_output.h"

#include <initializer_list>
#include <string>
#include <utility>

#include <gtest/gtest.h>

namespace dsb::cli {
namespace {

using snapshot::TestCaseResult;
using snapshot::TestKind;
using snapshot::TestRunResult;
using snapshot::TestStatus;

TestCaseResult Case(TestStatus status, TestKind kind = TestKind::kSnapshot) {
  return {.story_id = "layout-card--default",
          .mode_id = "dark-normal-100",
          .mode = "dark,normal,100",
          .kind = kind,
          .status = status};
}

// A run with `count` cases of each given status.
TestRunResult RunOf(std::initializer_list<std::pair<TestStatus, int>> statuses,
                    double duration_ms = 12.0) {
  TestRunResult run;
  for (const auto& [status, count] : statuses) {
    for (int i = 0; i < count; ++i) {
      run.Add(Case(status));
    }
  }
  run.duration_ms = duration_ms;
  return run;
}

TEST(FormatTestCase, LinesUpStatusKindStoryAndMode) {
  EXPECT_EQ(FormatTestCase(Case(TestStatus::kPassed, TestKind::kSmoke), false),
            "PASS     smoke     layout-card--default  dark,normal,100\n");
  EXPECT_EQ(FormatTestCase(Case(TestStatus::kMissingBaseline), false),
            "MISSING  snapshot  layout-card--default  dark,normal,100\n");
}

TEST(FormatTestCase, NamesEveryStatus) {
  EXPECT_TRUE(FormatTestCase(Case(TestStatus::kFailed), false).starts_with("FAIL     "));
  EXPECT_TRUE(FormatTestCase(Case(TestStatus::kUpdated), false).starts_with("UPDATED  "));
  EXPECT_TRUE(FormatTestCase(Case(TestStatus::kSkipped), false).starts_with("SKIP     "));
  EXPECT_TRUE(FormatTestCase(Case(TestStatus::kError), false).starts_with("ERROR    "));
}

TEST(FormatTestCase, IndentsTheMessageAndTheEvidence) {
  TestCaseResult test = Case(TestStatus::kFailed);
  test.message = "100 pixels differ\nnear the title";
  test.actual_path = "out/layout-card--default/dark-normal-100.actual.png";
  test.diff_path = "out/layout-card--default/dark-normal-100.diff.png";
  test.baseline_path = "__snapshots__/layout-card--default/dark-normal-100.png";  // not shown
  const std::string indent(19, ' ');
  EXPECT_EQ(FormatTestCase(test, false),
            "FAIL     snapshot  layout-card--default  dark,normal,100\n" + indent
                + "100 pixels differ\n" + indent + "near the title\n" + indent
                + "actual: " + test.actual_path.string() + "\n" + indent
                + "diff: " + test.diff_path.string() + "\n");
}

TEST(FormatTestCase, LeavesOutAModeThatCouldNotBeRead) {
  TestCaseResult test = Case(TestStatus::kError);
  test.mode.clear();
  EXPECT_EQ(FormatTestCase(test, false), "ERROR    snapshot  layout-card--default\n");
}

TEST(FormatTestCase, ColoursOnlyTheStatus) {
  EXPECT_EQ(FormatTestCase(Case(TestStatus::kPassed), true),
            "\x1b[32mPASS   \x1b[0m  snapshot  layout-card--default  dark,normal,100\n");
  EXPECT_TRUE(FormatTestCase(Case(TestStatus::kFailed), true).starts_with("\x1b[31mFAIL"));
}

TEST(FormatTestSummary, CountsOnlyTheStatusesThatOccurred) {
  EXPECT_EQ(FormatTestSummary(RunOf({{TestStatus::kPassed, 6}}), false),
            "PASSED: 6 cases, 6 passed in 12 ms\n");
  EXPECT_EQ(FormatTestSummary(RunOf({{TestStatus::kPassed, 1}}), false),
            "PASSED: 1 case, 1 passed in 12 ms\n");
}

TEST(FormatTestSummary, ListsEveryProblem) {
  const TestRunResult run = RunOf({{TestStatus::kPassed, 3},
                                   {TestStatus::kFailed, 2},
                                   {TestStatus::kMissingBaseline, 1},
                                   {TestStatus::kUpdated, 1},
                                   {TestStatus::kSkipped, 1},
                                   {TestStatus::kError, 2}},
                                  2345.0);
  EXPECT_EQ(FormatTestSummary(run, false),
            "FAILED: 10 cases, 3 passed, 2 failed, 1 missing baseline, 1 updated, 1 skipped, "
            "2 errors in 2.35 s\n");
}

TEST(FormatTestSummary, GivesATimeThatRoundsToASecondInSeconds) {
  EXPECT_EQ(FormatTestSummary(RunOf({{TestStatus::kPassed, 1}}, 999.4), false),
            "PASSED: 1 case, 1 passed in 999 ms\n");
  EXPECT_EQ(FormatTestSummary(RunOf({{TestStatus::kPassed, 1}}, 999.7), false),
            "PASSED: 1 case, 1 passed in 1.00 s\n");
}

TEST(FormatTestSummary, UsesPluralsWhereTheyDiffer) {
  EXPECT_EQ(
      FormatTestSummary(RunOf({{TestStatus::kMissingBaseline, 2}, {TestStatus::kError, 1}}), false),
      "FAILED: 3 cases, 0 passed, 2 missing baselines, 1 error in 12 ms\n");
}

TEST(FormatTestSummary, CountsUpdatesAsPassing) {
  EXPECT_TRUE(
      FormatTestSummary(RunOf({{TestStatus::kUpdated, 2}}), false).starts_with("PASSED: 2 cases"));
}

TEST(FormatTestSummary, ExplainsARunThatStoppedEarly) {
  TestRunResult run = RunOf({{TestStatus::kFailed, 1}});
  run.stopped_early = true;
  EXPECT_EQ(FormatTestSummary(run, false),
            "FAILED: 1 case, 0 passed, 1 failed in 12 ms\n"
            "Stopped at the first problem (--fail-fast); the remaining cases did not run.\n");
}

TEST(FormatTestSummary, ColoursTheVerdict) {
  EXPECT_TRUE(FormatTestSummary(RunOf({{TestStatus::kPassed, 1}}), true)
                  .starts_with("\x1b[1;32mPASSED\x1b[0m: "));
  EXPECT_TRUE(FormatTestSummary(RunOf({{TestStatus::kFailed, 1}}), true)
                  .starts_with("\x1b[1;31mFAILED\x1b[0m: "));
}

}  // namespace
}  // namespace dsb::cli
