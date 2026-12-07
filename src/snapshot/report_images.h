#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/snapshot/test_types.h"

namespace dsb::snapshot {

/// The part an evidence image plays in a snapshot case.
enum class ImageRole { kBaseline, kActual, kDiff };

/// Every role, in the order the report shows them.
inline constexpr std::array<ImageRole, 3> kImageRoles{ImageRole::kBaseline, ImageRole::kActual,
                                                      ImageRole::kDiff};

/// "baseline", "actual" or "diff".
[[nodiscard]] std::string_view ImageRoleName(ImageRole role) noexcept;

/// The case's evidence file in `role` (baseline_path, actual_path or diff_path).
[[nodiscard]] const std::filesystem::path& EvidenceFile(const TestCaseResult& c,
                                                        ImageRole role) noexcept;

/// Whether the report shows a case's image in `role`: a failed snapshot shows all three, a
/// missing baseline the actual image, an updated baseline the new baseline and its diff, a case
/// in error its actual image (an unreadable baseline) or all three (a baseline that differed and
/// could not be updated), each only when the case names a file for it. Other cases have nothing
/// to review.
[[nodiscard]] bool ShowsImage(const TestCaseResult& c, ImageRole role) noexcept;

/// The report-relative URLs of one case's images. A role the report shows with an empty URL
/// is an image that could not be found.
struct CaseImages {
  std::array<std::string, kImageRoles.size()> urls{};

  [[nodiscard]] const std::string& Url(ImageRole role) const {
    return urls[static_cast<std::size_t>(role)];
  }
};

/// Copies the images the report shows into `<directory>/images/<story-id>/<mode-id>.<role>.png`,
/// so the report directory can be moved or archived as a whole, and returns the URLs for each
/// case of `result`, in order. An evidence file that no longer exists is left out (the page
/// says so); cases whose ids are not plain file names (ValidateSnapshotKey) show no images.
/// Fails when a file cannot be copied.
[[nodiscard]] Expected<std::vector<CaseImages>> CopyReportImages(
    const TestRunResult& result, const std::filesystem::path& directory);

}  // namespace dsb::snapshot
