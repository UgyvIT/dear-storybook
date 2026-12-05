#pragma once

// What `test` prints: a line per case as it finishes, and a summary.

#include <string>

#include "dsb/snapshot/test_types.h"

namespace dsb::cli {

/// A finished case:
///
///     FAIL     snapshot  layout-card--default  dark,normal,100
///              100 pixels differ (2.50% of 4000); 0 allowed
///              actual: out/layout-card--default/dark-normal-100.actual.png
///
/// The status and kind columns line up; the message and the evidence files follow, indented.
/// No timing, so that the same run prints the same lines. `colour` colours the status.
[[nodiscard]] std::string FormatTestCase(const snapshot::TestCaseResult& test, bool colour);

/// The verdict and the counts, "FAILED: 12 cases, 10 passed, 1 failed, 1 missing baseline in
/// 1.24 s", leaving out statuses that did not occur; and a note when fail-fast ended the run.
[[nodiscard]] std::string FormatTestSummary(const snapshot::TestRunResult& result, bool colour);

}  // namespace dsb::cli
