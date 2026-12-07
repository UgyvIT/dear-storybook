#include "report_images.h"

#include <cstddef>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "dsb/base/error.h"
#include "dsb/base/file_io.h"
#include "dsb/snapshot/snapshot_store.h"

namespace dsb::snapshot {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kImageFolder = "images";

// Copies one image; returns its URL, or an empty URL when the source no longer exists.
Expected<std::string> CopyImage(const fs::path& source, const fs::path& directory,
                                const TestCaseResult& c, ImageRole role) {
  std::error_code error;
  if (!fs::is_regular_file(source, error)) {
    return std::string();
  }
  std::string url =
      std::format("{}/{}/{}.{}.png", kImageFolder, c.story_id, c.mode_id, ImageRoleName(role));
  const fs::path target = directory / fs::path(url);
  if (Expected<void> created = EnsureDirectory(target.parent_path()); !created) {
    return Unexpected(std::move(created).error());
  }
  // With --out <report>/images the run wrote its evidence where the report keeps it already,
  // and a file cannot be copied onto itself.
  if (std::error_code ignored; fs::equivalent(source, target, ignored)) {
    return url;
  }
  fs::copy_file(source, target, fs::copy_options::overwrite_existing, error);
  if (error) {
    return MakeError(
        ErrorCode::kIo,
        std::format("Cannot copy {} into the report: {}", source.generic_string(), error.message()),
        target.generic_string());
  }
  return url;
}

}  // namespace

std::string_view ImageRoleName(ImageRole role) noexcept {
  switch (role) {
    case ImageRole::kBaseline:
      return "baseline";
    case ImageRole::kActual:
      return "actual";
    case ImageRole::kDiff:
      return "diff";
  }
  return "image";
}

const fs::path& EvidenceFile(const TestCaseResult& c, ImageRole role) noexcept {
  switch (role) {
    case ImageRole::kActual:
      return c.actual_path;
    case ImageRole::kDiff:
      return c.diff_path;
    case ImageRole::kBaseline:
      break;
  }
  return c.baseline_path;
}

bool ShowsImage(const TestCaseResult& c, ImageRole role) noexcept {
  if (c.kind != TestKind::kSnapshot || EvidenceFile(c, role).empty()) {
    return false;
  }
  switch (c.status) {
    case TestStatus::kFailed:
    case TestStatus::kUpdated:
      return true;
    // A missing or unreadable baseline has nothing to show in that role, even though its path
    // is known: only the actual image is there to review.
    case TestStatus::kMissingBaseline:
      return role == ImageRole::kActual;
    // A diff means the baseline was read and compared, and only the new one could not be
    // written: what changed is to review, as in a failed case.
    case TestStatus::kError:
      return role == ImageRole::kActual || !c.diff_path.empty();
    case TestStatus::kPassed:
    case TestStatus::kSkipped:
      break;
  }
  return false;
}

Expected<std::vector<CaseImages>> CopyReportImages(const TestRunResult& result,
                                                   const fs::path& directory) {
  std::vector<CaseImages> images(result.cases.size());
  for (std::size_t i = 0; i < result.cases.size(); ++i) {
    const TestCaseResult& c = result.cases[i];
    if (!ValidateSnapshotKey(c.story_id, c.mode_id)) {
      continue;
    }
    for (const ImageRole role : kImageRoles) {
      if (!ShowsImage(c, role)) {
        continue;
      }
      Expected<std::string> url = CopyImage(EvidenceFile(c, role), directory, c, role);
      if (!url) {
        return Unexpected(std::move(url).error());
      }
      images[i].urls[static_cast<std::size_t>(role)] = std::move(url).value();
    }
  }
  return images;
}

}  // namespace dsb::snapshot
