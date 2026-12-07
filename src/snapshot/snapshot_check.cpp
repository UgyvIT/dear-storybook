#include "snapshot_check.h"

#include <format>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/image/png.h"
#include "dsb/snapshot/evidence.h"
#include "dsb/snapshot/test_runner.h"

namespace dsb::snapshot {
namespace {

void AppendNote(std::string& message, std::string_view note) {
  if (!message.empty()) {
    message += "; ";
  }
  message += note;
}

}  // namespace

std::string DescribeDiff(const DiffResult& diff, const DiffOptions& options, const Image& baseline,
                         const Image& actual) {
  if (diff.size_mismatch) {
    return std::format("The size changed from {}x{} to {}x{}", baseline.Width(), baseline.Height(),
                       actual.Width(), actual.Height());
  }
  std::string text = std::format("{} {} ({:.2f}% of {}); {} allowed", diff.diff_pixels,
                                 diff.diff_pixels == 1 ? "pixel differs" : "pixels differ",
                                 diff.diff_ratio * 100.0, diff.total_pixels,
                                 AllowedDiffPixels(options, diff.total_pixels));
  if (diff.antialiased_pixels > 0) {
    text += std::format("; {} anti-aliased ignored", diff.antialiased_pixels);
  }
  return text;
}

SnapshotChecker::SnapshotChecker(const SnapshotStore& store, SnapshotCheckOptions options)
    : store_(&store), options_(std::move(options)) {}

void SnapshotChecker::Check(const StoryEntry& story, const Expected<harness::RenderOutput>& render,
                            TestCaseResult& result) const {
  RemoveStaleEvidence(result);  // whatever it finds now, an earlier run's images are out of date
  if (story.snapshot.skip) {
    result.status = TestStatus::kSkipped;
    result.message = story.snapshot.skip_reason.empty() ? "Skipped by the story's snapshot options"
                                                        : story.snapshot.skip_reason;
    return;
  }
  if (!render) {
    result.status = TestStatus::kError;
    result.message = "Not compared: the story failed to render: " + render.error().message;
    return;
  }
  result.metrics = render->metrics;
  // An id no baseline can be named by: none could be read, written or shown in the report.
  if (Expected<void> key = ValidateSnapshotKey(result.story_id, result.mode_id); !key) {
    result.status = TestStatus::kError;
    result.message = "Not compared: " + key.error().message;
    return;
  }
  result.baseline_path = store_->PathFor(result.story_id, result.mode_id);
  const Expected<Image> baseline = store_->Load(result.story_id, result.mode_id);
  if (baseline) {
    Judge(*baseline, render->image, EffectiveDiffOptions(options_.defaults, story.snapshot),
          result);
  } else if (baseline.error().code == ErrorCode::kNotFound) {
    HandleMissing(render->image, result);
  } else {
    HandleUnreadable(render->image, baseline.error(), result);
  }
}

void SnapshotChecker::Judge(const Image& baseline, const Image& actual, const DiffOptions& options,
                            TestCaseResult& result) const {
  result.diff = Compare(baseline, actual, options);
  if (result.diff.passed) {
    result.status = TestStatus::kPassed;
    if (result.diff.diff_pixels > 0) {
      result.message = "Within tolerance: " + DescribeDiff(result.diff, options, baseline, actual);
    }
    result.diff.diff_image = Image{};
    return;
  }
  const std::string description = DescribeDiff(result.diff, options, baseline, actual);
  if (options_.update_baselines) {
    Accept(actual, "Baseline updated: " + description, result);
    if (result.status == TestStatus::kError) {
      AppendNote(result.message, description);  // what the baseline would have taken in
    }
    WriteDiff(result);
    return;
  }
  result.status = TestStatus::kFailed;
  result.message = description;
  result.actual_path = WriteEvidence(actual, EvidenceKind::kActual, result);
  WriteDiff(result);
}

void SnapshotChecker::WriteDiff(TestCaseResult& result) const {
  result.diff_path = WriteEvidence(result.diff.diff_image, EvidenceKind::kDiff, result);
  // Written, it is not held as well: a run that many stories fail would hold all their diffs.
  if (!result.diff_path.empty()) {
    result.diff.diff_image = Image{};
  }
}

void SnapshotChecker::HandleMissing(const Image& actual, TestCaseResult& result) const {
  if (options_.update_baselines) {
    Accept(actual, "New baseline written", result);
    return;
  }
  result.status = TestStatus::kMissingBaseline;
  result.message = "No baseline yet: review the actual image and accept it as the baseline";
  result.actual_path = WriteEvidence(actual, EvidenceKind::kActual, result);
}

void SnapshotChecker::HandleUnreadable(const Image& actual, const Error& error,
                                       TestCaseResult& result) const {
  // A file that is no PNG it can take (damaged, a Git LFS pointer, too large) is replaced, as
  // accepting a baseline replaces it; one that cannot be read at all is left alone.
  const bool damaged = error.code == ErrorCode::kParse || error.code == ErrorCode::kUnsupported;
  if (options_.update_baselines && damaged) {
    Accept(actual, "Unreadable baseline replaced: " + error.message, result);
    return;
  }
  result.status = TestStatus::kError;
  result.message = "Cannot read the baseline: " + error.message;
  result.actual_path = WriteEvidence(actual, EvidenceKind::kActual, result);
}

void SnapshotChecker::Accept(const Image& actual, std::string message,
                             TestCaseResult& result) const {
  if (Expected<void> saved = store_->Save(result.story_id, result.mode_id, actual); !saved) {
    result.status = TestStatus::kError;
    result.message = "Cannot write the baseline: " + saved.error().message;
    // What the baseline would have become, to review once it can be written.
    result.actual_path = WriteEvidence(actual, EvidenceKind::kActual, result);
    return;
  }
  result.status = TestStatus::kUpdated;
  result.message = std::move(message);
}

std::filesystem::path SnapshotChecker::WriteEvidence(const Image& image, EvidenceKind kind,
                                                     TestCaseResult& result) const {
  if (options_.output_dir.empty() || image.Empty()) {
    return {};
  }
  std::filesystem::path path =
      EvidencePath(options_.output_dir, result.story_id, result.mode_id, kind);
  if (Expected<void> written = WritePngFile(path, image); !written) {
    AppendNote(result.message, std::format("could not write {}: {}", path.generic_string(),
                                           written.error().message));
    return {};
  }
  return path;
}

void SnapshotChecker::RemoveStaleEvidence(const TestCaseResult& result) const {
  RemoveEvidence(options_.output_dir, result.story_id, result.mode_id);
}

}  // namespace dsb::snapshot
