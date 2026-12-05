#pragma once

#include <filesystem>
#include <string>

#include "dsb/base/expected.h"
#include "dsb/snapshot/test_types.h"

namespace dsb::snapshot {

/// A test run as JUnit XML, the format CI systems (GitHub Actions, GitLab, Jenkins, Azure
/// Pipelines) read test results from:
///
/// - one <testsuites name="DearStorybook"> with the totals;
/// - one <testsuite> per test kind ("smoke", "snapshot"), in the order the run first used them;
/// - one <testcase> per case, in run order, with the story id as classname and the mode id as
///   name;
/// - <failure> for failed cases and missing baselines (type "smoke", "snapshot" or
///   "missing-baseline"), <error> for errors, <skipped> for skipped cases. The element text
///   repeats the message and adds the evidence paths and, for smoke cases, the story's log.
///   Passing and updated cases with a message (a tolerated difference, a written baseline)
///   carry it in <system-out>.
///
/// Times are in seconds. There is no timestamp or host name, so the same run gives the same
/// document. All text is escaped, and characters XML cannot carry become U+FFFD, so the
/// document is well-formed whatever the stories logged.
[[nodiscard]] std::string JUnitXml(const TestRunResult& result);

/// Writes JUnitXml(result) to `path` atomically, creating missing directories.
[[nodiscard]] Expected<void> WriteJUnit(const TestRunResult& result,
                                        const std::filesystem::path& path);

}  // namespace dsb::snapshot
