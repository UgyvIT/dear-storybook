#include "dsb/snapshot/test_types.h"

#include <string_view>
#include <utility>

namespace dsb::snapshot {

std::string_view TestKindName(TestKind kind) noexcept {
  switch (kind) {
    case TestKind::kSmoke:
      return "smoke";
    case TestKind::kSnapshot:
      return "snapshot";
  }
  return "unknown";
}

std::string_view TestStatusName(TestStatus status) noexcept {
  switch (status) {
    case TestStatus::kPassed:
      return "passed";
    case TestStatus::kFailed:
      return "failed";
    case TestStatus::kMissingBaseline:
      return "missing-baseline";
    case TestStatus::kUpdated:
      return "updated";
    case TestStatus::kSkipped:
      return "skipped";
    case TestStatus::kError:
      return "error";
  }
  return "unknown";
}

bool IsProblem(TestStatus status) noexcept {
  return status == TestStatus::kFailed || status == TestStatus::kMissingBaseline
         || status == TestStatus::kError;
}

void TestRunResult::Add(TestCaseResult result) {
  switch (result.status) {
    case TestStatus::kPassed:
      ++passed;
      break;
    case TestStatus::kFailed:
      ++failed;
      break;
    case TestStatus::kMissingBaseline:
      ++missing;
      break;
    case TestStatus::kUpdated:
      ++updated;
      break;
    case TestStatus::kSkipped:
      ++skipped;
      break;
    case TestStatus::kError:
      ++errors;
      break;
  }
  cases.push_back(std::move(result));
}

int TestRunResult::Total() const noexcept {
  return static_cast<int>(cases.size());
}

int TestRunResult::Problems() const noexcept {
  return failed + missing + errors;
}

bool TestRunResult::Succeeded() const noexcept {
  return Problems() == 0;
}

}  // namespace dsb::snapshot
