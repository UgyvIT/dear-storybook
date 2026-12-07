#pragma once

#include <filesystem>
#include <string_view>

namespace dsb::snapshot {

/// The images a test run leaves for a case it found wrong.
enum class EvidenceKind {
  kActual,  ///< What the story looks like now.
  kDiff,    ///< Where it differs from the baseline.
};

/// Where a run with output directory `output_dir` leaves an evidence image:
/// `<output_dir>/<story-id>/<mode-id>.actual.png` or `.diff.png`. Only builds the path; pass
/// ids from the registry and ModeId() (see ValidateSnapshotKey).
[[nodiscard]] std::filesystem::path EvidencePath(const std::filesystem::path& output_dir,
                                                 std::string_view story_id,
                                                 std::string_view mode_id, EvidenceKind kind);

/// Deletes the evidence images an earlier run left for a story in a mode, before the case is
/// checked again and when its baseline is accepted, so the output directory shows only what
/// is still wrong. Missing files are the usual case and not an error; nothing is done for an empty
/// output directory, nor for ids that name no snapshot (ValidateSnapshotKey).
void RemoveEvidence(const std::filesystem::path& output_dir, std::string_view story_id,
                    std::string_view mode_id);

}  // namespace dsb::snapshot
