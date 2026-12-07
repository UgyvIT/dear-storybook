#pragma once

// Requests and results of running the tests and of comparing one story with its baseline.

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "dsb/core/mode_matrix.h"
#include "dsb/image/diff.h"
#include "dsb/image/image.h"
#include "dsb/snapshot/test_types.h"

namespace dsb::services {

struct TestParams {
  /// Comma-separated globs on story ids and paths; empty: every story. A filter that matches
  /// no story is an error, so a typo cannot pass a CI run, and so is a storybook without
  /// stories.
  std::string filter{};
  /// Mode matrix expressions. With no expressions and no axes, every story is tested in its
  /// own modes, else in the project's default modes. Modes asked for explicitly apply to every
  /// story, its own modes notwithstanding.
  std::vector<std::string> modes{};
  ModeAxisLists axes{};
  std::vector<snapshot::TestKind> kinds{snapshot::TestKind::kSmoke, snapshot::TestKind::kSnapshot};
  bool update_baselines = false;       ///< Write missing and changed baselines instead of failing.
  bool fail_fast = false;              ///< Stop at the first problem.
  std::filesystem::path output_dir{};  ///< Evidence images; empty: the project's output dir.
};

/// Called with each test case as soon as it is finished.
using TestProgress = std::function<void(const snapshot::TestCaseResult&)>;

struct DiffParams {
  std::string story{};
  std::string mode{};  ///< A mode string; empty or blank: the story's first test mode.
};

/// A story's current image compared with its baseline, the way the snapshot test compares it.
struct DiffReport {
  std::string story{};
  std::string mode{};     ///< Canonical mode string.
  std::string mode_id{};  ///< The baseline's file name stem.
  std::filesystem::path baseline_path{};
  DiffOptions options{};  ///< The story's effective tolerance.
  DiffResult diff{};      ///< Counts and verdict; its diff image is in `triptych`.
  /// Baseline, actual and diff side by side under captions; for people and agents to look at.
  Image triptych{};
};

}  // namespace dsb::services
