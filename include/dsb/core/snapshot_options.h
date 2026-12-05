#pragma once

#include <optional>
#include <string>

namespace dsb {

/// Per-story snapshot settings over the project's diff defaults. Prefer fixing a flaky story
/// to loosening its tolerance: snapshots are rendered deterministically.
struct SnapshotOptions {
  bool skip = false;                       ///< Smoke-tested but never compared with a baseline.
  std::string skip_reason{};               ///< Shown in reports when skipped.
  std::optional<double> threshold{};       ///< Per-pixel colour distance, 0 (exact) .. 1.
  std::optional<double> max_diff_ratio{};  ///< Share of pixels allowed to differ.
  std::optional<int> max_diff_pixels{};    ///< Number of pixels allowed to differ.

  bool operator==(const SnapshotOptions&) const = default;
};

}  // namespace dsb
