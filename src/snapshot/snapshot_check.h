#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/core/registry.h"
#include "dsb/harness/render_story.h"
#include "dsb/image/diff.h"
#include "dsb/snapshot/evidence.h"
#include "dsb/snapshot/snapshot_store.h"
#include "dsb/snapshot/test_types.h"

namespace dsb::snapshot {

/// What the snapshot check of a run shares across cases.
struct SnapshotCheckOptions {
  DiffOptions defaults{};              ///< The project's diff options.
  bool update_baselines = false;       ///< See TestRunOptions::update_baselines.
  std::filesystem::path output_dir{};  ///< See TestRunOptions::output_dir.
};

/// Compares renders with their baselines and records the verdict in a TestCaseResult:
///
/// - a story whose SnapshotOptions skip it: kSkipped with the reason;
/// - a render that failed: kError, since there is nothing to compare;
/// - a story or mode id that cannot name a baseline (ValidateSnapshotKey): kError, nothing
///   written;
/// - no baseline: kMissingBaseline, the actual image written to the output directory; or in
///   update mode the baseline written and kUpdated;
/// - an unreadable baseline: kError;
/// - within the story's tolerance: kPassed (with a note when some pixels were tolerated);
/// - beyond it: kFailed, the actual and diff images written; or in update mode the baseline
///   replaced, the diff image written, and kUpdated.
///
/// A baseline that cannot be written in update mode makes the case kError, with the actual
/// image written to review, and the description and image of the diff when there is one.
///
/// Every case first deletes the images a previous run may have left for it, so the output
/// directory shows only what the latest run found wrong. A failure to write an evidence image
/// is noted in the message and leaves the case's status alone.
class SnapshotChecker {
 public:
  /// `store` must outlive the checker.
  SnapshotChecker(const SnapshotStore& store, SnapshotCheckOptions options);

  /// Checks `render` of `story`; `result` must already name the story and the mode.
  void Check(const StoryEntry& story, const Expected<harness::RenderOutput>& render,
             TestCaseResult& result) const;

 private:
  void Judge(const Image& baseline, const Image& actual, const DiffOptions& options,
             TestCaseResult& result) const;
  void HandleMissing(const Image& actual, TestCaseResult& result) const;
  // A baseline that exists but does not load: replaced when updating, an error otherwise.
  void HandleUnreadable(const Image& actual, const Error& error, TestCaseResult& result) const;
  // Writes `actual` as the baseline: kUpdated with `message`, or kError.
  void Accept(const Image& actual, std::string message, TestCaseResult& result) const;
  // Writes an evidence image to the output directory; returns its path, or an empty path when
  // there is no output directory or the write failed (noted in the message).
  [[nodiscard]] std::filesystem::path WriteEvidence(const Image& image, EvidenceKind kind,
                                                    TestCaseResult& result) const;
  // Writes the result's diff image as evidence, and keeps it in the result only where it could
  // not be written.
  void WriteDiff(TestCaseResult& result) const;
  void RemoveStaleEvidence(const TestCaseResult& result) const;

  const SnapshotStore* store_;
  SnapshotCheckOptions options_;
};

/// "12 pixels differ (0.25% of 4800); 0 allowed" or "The size changed from 120x40 to 130x40".
[[nodiscard]] std::string DescribeDiff(const DiffResult& diff, const DiffOptions& options,
                                       const Image& baseline, const Image& actual);

}  // namespace dsb::snapshot
