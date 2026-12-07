#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/image/diff.h"
#include "dsb/snapshot/test_runner.h"

#include "snapshot_stories.h"
#include "support/temp_dir.h"

namespace dsb::snapshot {

/// A test runner over SnapshotStories with its baselines and evidence in a temporary directory.
class RunnerTest : public ::testing::Test {
 protected:
  /// The mode id of Mode{}, where stories without their own modes are tested by default.
  static constexpr std::string_view kDefaultModeId = "dark-normal-100";

  [[nodiscard]] std::filesystem::path BaselineDir() const { return temp_.Path() / "baselines"; }
  [[nodiscard]] std::filesystem::path OutputDir() const { return temp_.Path() / "dsb-out"; }

  [[nodiscard]] TestRunner Runner(DiffOptions defaults = {}) const;
  /// Options selecting `filter`, writing evidence to OutputDir().
  [[nodiscard]] TestRunOptions Options(std::string filter) const;
  [[nodiscard]] TestRunResult Run(const TestRunOptions& options) const;
  /// Runs `filter` with default options.
  [[nodiscard]] TestRunResult Run(std::string filter) const;

  /// Records the baselines of the stories `filter` selects with an update run. These helpers
  /// throw when they cannot do their part, which ends the test with the reason.
  void Record(std::string filter) const;
  /// Inverts the colours of `area` in a baseline, so the next comparison finds exactly its
  /// pixels different. Keep the area inside the padding (plain background), and both sides at
  /// least 2 pixels: thinner lines may be judged anti-aliasing.
  void Tamper(std::string_view story_id, std::string_view mode_id, const Rect& area) const;
  /// The image a story draws in Mode{}.
  [[nodiscard]] Image Rendered(std::string_view story_id) const;

  /// The case of `story_id` and `kind` in `mode_id`; an empty case (and a test failure) when
  /// the run has none.
  [[nodiscard]] static TestCaseResult Case(const TestRunResult& result, std::string_view story_id,
                                           TestKind kind,
                                           std::string_view mode_id = kDefaultModeId);

  testing::SnapshotStories stories_;
  testing::TempDir temp_;
};

}  // namespace dsb::snapshot
