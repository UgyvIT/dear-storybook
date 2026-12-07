#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/harness/log_capture.h"
#include "dsb/harness/metrics.h"
#include "dsb/image/diff.h"

namespace dsb::snapshot {

/// What a test case checks. Every story is a test: each selected kind runs once per story and
/// mode, on the same render.
enum class TestKind {
  kSmoke,     ///< The story renders without errors or warnings and draws something.
  kSnapshot,  ///< The image matches the story's baseline for the mode.
};

/// How a test case ended.
enum class TestStatus {
  kPassed,
  kFailed,           ///< The check found a problem with the story.
  kMissingBaseline,  ///< There is no baseline to compare with: a failure until one is accepted.
  kUpdated,          ///< The baseline was written in update mode; counts as passing.
  kSkipped,          ///< Not checked, e.g. a story whose SnapshotOptions skip it.
  /// The check could not run: an invalid mode, an unreadable baseline, or (for a snapshot) a
  /// story that failed to render.
  kError,
};

/// "smoke" or "snapshot": the stable name used in reports and machine-readable output.
[[nodiscard]] std::string_view TestKindName(TestKind kind) noexcept;

/// "passed", "failed", "missing-baseline", "updated", "skipped" or "error".
[[nodiscard]] std::string_view TestStatusName(TestStatus status) noexcept;

/// True for the statuses that fail a run: failed, missing baseline and error.
[[nodiscard]] bool IsProblem(TestStatus status) noexcept;

/// The outcome of one check of one story in one mode.
struct TestCaseResult {
  std::string story_id{};    ///< "display-status-badge--long-text".
  std::string story_path{};  ///< "Display/Status badge/Long text", for people.
  /// ModeId(), e.g. "light-compact-150"; empty when the story's modes could not be read.
  std::string mode_id{};
  /// FormatMode(), e.g. "light,compact,150"; for unreadable modes, the story's expressions.
  std::string mode{};
  TestKind kind = TestKind::kSmoke;
  TestStatus status = TestStatus::kPassed;
  /// Why the case failed, was skipped or updated, or what was tolerated. Empty for a clean pass.
  std::string message{};
  harness::StoryMetrics metrics{};        ///< Of the render; zero when it failed.
  std::vector<harness::LogEntry> logs{};  ///< Smoke cases: everything the story logged.
  /// Snapshot cases that compared images. The diff image is kept only when they differed
  /// beyond the tolerance (failed, or updated in update mode) and it could not be written to
  /// the output directory (none was given, or the write failed); a written one is diff_path.
  DiffResult diff{};
  std::filesystem::path baseline_path{};  ///< Snapshot cases: the baseline, even if missing.
  std::filesystem::path actual_path{};    ///< The image written for a failed or missing case.
  std::filesystem::path diff_path{};      ///< The diff image written for a changed image.
  double duration_ms = 0.0;               ///< Wall-clock time, rendering included.

  /// What names the case among the story's: the mode id, or the mode expressions of a story
  /// whose modes could not be read.
  [[nodiscard]] std::string_view ModeName() const noexcept {
    return mode_id.empty() ? std::string_view(mode) : std::string_view(mode_id);
  }
};

/// Every case of a test run in the order they ran, with counts by status.
struct TestRunResult {
  std::vector<TestCaseResult> cases{};
  int passed = 0;
  int failed = 0;
  int missing = 0;
  int updated = 0;
  int skipped = 0;
  int errors = 0;
  double duration_ms = 0.0;    ///< Wall-clock time of the whole run.
  bool stopped_early = false;  ///< Fail-fast ended the run at its first problem.

  /// Appends a case and counts its status, keeping the counts in step with `cases`.
  void Add(TestCaseResult result);
  /// The number of cases.
  [[nodiscard]] int Total() const noexcept;
  /// The cases that failed, missed their baseline or had an error: those IsProblem names.
  [[nodiscard]] int Problems() const noexcept;
  /// True when no case is a problem.
  [[nodiscard]] bool Succeeded() const noexcept;
};

}  // namespace dsb::snapshot
