#include "dsb/snapshot/test_types.h"

#include <array>

#include <gtest/gtest.h>

namespace dsb::snapshot {
namespace {

TestCaseResult WithStatus(TestStatus status) {
  TestCaseResult result;
  result.status = status;
  return result;
}

TEST(TestTypesTest, NamesEveryKind) {
  EXPECT_EQ(TestKindName(TestKind::kSmoke), "smoke");
  EXPECT_EQ(TestKindName(TestKind::kSnapshot), "snapshot");
}

TEST(TestTypesTest, NamesEveryStatus) {
  EXPECT_EQ(TestStatusName(TestStatus::kPassed), "passed");
  EXPECT_EQ(TestStatusName(TestStatus::kFailed), "failed");
  EXPECT_EQ(TestStatusName(TestStatus::kMissingBaseline), "missing-baseline");
  EXPECT_EQ(TestStatusName(TestStatus::kUpdated), "updated");
  EXPECT_EQ(TestStatusName(TestStatus::kSkipped), "skipped");
  EXPECT_EQ(TestStatusName(TestStatus::kError), "error");
}

TEST(TestTypesTest, TreatsFailuresMissingBaselinesAndErrorsAsProblems) {
  EXPECT_FALSE(IsProblem(TestStatus::kPassed));
  EXPECT_TRUE(IsProblem(TestStatus::kFailed));
  EXPECT_TRUE(IsProblem(TestStatus::kMissingBaseline));
  EXPECT_FALSE(IsProblem(TestStatus::kUpdated));
  EXPECT_FALSE(IsProblem(TestStatus::kSkipped));
  EXPECT_TRUE(IsProblem(TestStatus::kError));
}

TEST(TestRunResultTest, CountsEachCaseByStatus) {
  TestRunResult result;
  for (const TestStatus status :
       {TestStatus::kPassed, TestStatus::kPassed, TestStatus::kFailed, TestStatus::kMissingBaseline,
        TestStatus::kUpdated, TestStatus::kSkipped, TestStatus::kError, TestStatus::kError}) {
    result.Add(WithStatus(status));
  }
  EXPECT_EQ(result.Total(), 8);
  const std::array counts{result.passed,  result.failed,  result.missing,
                          result.updated, result.skipped, result.errors};
  EXPECT_EQ(counts, (std::array{2, 1, 1, 1, 1, 2}));
  EXPECT_EQ(result.cases[2].status, TestStatus::kFailed);
}

TEST(TestRunResultTest, SucceedsWithoutProblems) {
  TestRunResult result;
  EXPECT_TRUE(result.Succeeded());
  result.Add(WithStatus(TestStatus::kPassed));
  result.Add(WithStatus(TestStatus::kUpdated));
  result.Add(WithStatus(TestStatus::kSkipped));
  EXPECT_TRUE(result.Succeeded());
  for (const TestStatus problem :
       {TestStatus::kFailed, TestStatus::kMissingBaseline, TestStatus::kError}) {
    TestRunResult failing;
    failing.Add(WithStatus(problem));
    EXPECT_FALSE(failing.Succeeded()) << TestStatusName(problem);
  }
}

}  // namespace
}  // namespace dsb::snapshot
