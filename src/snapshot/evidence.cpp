#include "dsb/snapshot/evidence.h"

#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

#include "dsb/snapshot/snapshot_store.h"

namespace dsb::snapshot {
namespace {

std::string_view Suffix(EvidenceKind kind) noexcept {
  switch (kind) {
    case EvidenceKind::kActual:
      return ".actual.png";
    case EvidenceKind::kDiff:
      return ".diff.png";
  }
  return ".png";
}

}  // namespace

std::filesystem::path EvidencePath(const std::filesystem::path& output_dir,
                                   std::string_view story_id, std::string_view mode_id,
                                   EvidenceKind kind) {
  std::filesystem::path path = output_dir / std::filesystem::path(story_id);
  path /= std::string(mode_id) + std::string(Suffix(kind));
  return path;
}

void RemoveEvidence(const std::filesystem::path& output_dir, std::string_view story_id,
                    std::string_view mode_id) {
  // An id that names no baseline names no evidence: its path could reach another case's.
  if (output_dir.empty() || !ValidateSnapshotKey(story_id, mode_id)) {
    return;
  }
  for (const EvidenceKind kind : {EvidenceKind::kActual, EvidenceKind::kDiff}) {
    std::error_code ignored;  // nothing to remove is the usual case
    std::filesystem::remove(EvidencePath(output_dir, story_id, mode_id, kind), ignored);
  }
}

}  // namespace dsb::snapshot
