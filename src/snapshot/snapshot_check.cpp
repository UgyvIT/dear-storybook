#include "snapshot_check.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>
#include <system_error>
#include <utility>

#include "dsb/image/png.h"
#include "dsb/snapshot/test_runner.h"

namespace dsb::snapshot {
namespace {

constexpr std::string_view kActualSuffix = ".actual.png";
constexpr std::string_view kDiffSuffix = ".diff.png";

// Compare's allowance: at most max(max_diff_pixels, floor(max_diff_ratio * pixels)) may differ.
long long AllowedPixels(const DiffResult& diff, const DiffOptions& options) {
  const double by_ratio = std::floor(options.max_diff_ratio * diff.total_pixels);
  return std::llround(std::max(static_cast<double>(options.max_diff_pixels), by_ratio));
}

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
  std::string text =
      std::format("{} {} ({:.2f}% of {}); {} allowed", diff.diff_pixels,
                  diff.diff_pixels == 1 ? "pixel differs" : "pixels differ",
                  diff.diff_ratio * 100.0, diff.total_pixels, AllowedPixels(diff, options));
  if (diff.antialiased_pixels > 0) {
    text += std::format("; {} anti-aliased ignored", diff.antialiased_pixels);
  }
  return text;
}

SnapshotChecker::SnapshotChecker(const SnapshotStore& store, SnapshotCheckOptions options)
    : store_(&store), options_(std::move(options)) {}

void SnapshotChecker::Check(const StoryEntry& story, const Expected<harness::RenderOutput>& render,
                            TestCaseResult& result) const {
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
  result.baseline_path = store_->PathFor(result.story_id, result.mode_id);
  const Expected<Image> baseline = store_->Load(result.story_id, result.mode_id);
  if (baseline) {
    Judge(*baseline, render->image, EffectiveDiffOptions(options_.defaults, story.snapshot),
          result);
  } else if (baseline.error().code == ErrorCode::kNotFound) {
    HandleMissing(render->image, result);
  } else {
    result.status = TestStatus::kError;
    result.message = "Cannot read the baseline: " + baseline.error().message;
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
    RemoveStaleEvidence(result);
    return;
  }
  const std::string description = DescribeDiff(result.diff, options, baseline, actual);
  if (options_.update_baselines) {
    Accept(actual, "Baseline updated: " + description, result);
    if (result.status == TestStatus::kUpdated) {
      result.diff_path = WriteEvidence(result.diff.diff_image, kDiffSuffix, result);
    }
    return;
  }
  result.status = TestStatus::kFailed;
  result.message = description;
  result.actual_path = WriteEvidence(actual, kActualSuffix, result);
  result.diff_path = WriteEvidence(result.diff.diff_image, kDiffSuffix, result);
}

void SnapshotChecker::HandleMissing(const Image& actual, TestCaseResult& result) const {
  if (options_.update_baselines) {
    Accept(actual, "New baseline written", result);
    return;
  }
  result.status = TestStatus::kMissingBaseline;
  result.message = "No baseline yet: review the actual image and accept it as the baseline";
  result.actual_path = WriteEvidence(actual, kActualSuffix, result);
}

void SnapshotChecker::Accept(const Image& actual, std::string message,
                             TestCaseResult& result) const {
  if (Expected<void> saved = store_->Save(result.story_id, result.mode_id, actual); !saved) {
    result.status = TestStatus::kError;
    result.message = "Cannot write the baseline: " + saved.error().message;
    return;
  }
  result.status = TestStatus::kUpdated;
  result.message = std::move(message);
  RemoveStaleEvidence(result);
}

std::filesystem::path SnapshotChecker::EvidencePath(const TestCaseResult& result,
                                                    std::string_view suffix) const {
  std::filesystem::path path = options_.output_dir / std::filesystem::path(result.story_id);
  path /= result.mode_id + std::string(suffix);
  return path;
}

std::filesystem::path SnapshotChecker::WriteEvidence(const Image& image, std::string_view suffix,
                                                     TestCaseResult& result) const {
  if (options_.output_dir.empty() || image.Empty()) {
    return {};
  }
  std::filesystem::path path = EvidencePath(result, suffix);
  if (Expected<void> written = WritePngFile(path, image); !written) {
    AppendNote(result.message, std::format("could not write {}: {}", path.generic_string(),
                                           written.error().message));
    return {};
  }
  return path;
}

void SnapshotChecker::RemoveStaleEvidence(const TestCaseResult& result) const {
  if (options_.output_dir.empty()) {
    return;
  }
  for (const std::string_view suffix : {kActualSuffix, kDiffSuffix}) {
    std::error_code ignored;  // nothing to remove is the usual case
    std::filesystem::remove(EvidencePath(result, suffix), ignored);
  }
}

}  // namespace dsb::snapshot
