#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/core/host_adapter.h"
#include "dsb/core/mode.h"
#include "dsb/core/registry.h"
#include "dsb/core/snapshot_options.h"
#include "dsb/harness/render_story.h"
#include "dsb/image/diff.h"
#include "dsb/snapshot/snapshot_store.h"
#include "dsb/snapshot/test_types.h"

namespace dsb {
class HostAdapter;
}

namespace dsb::snapshot {

/// What a test run covers and how it treats baselines.
struct TestRunOptions {
  /// Comma-separated globs over story ids and paths ("Display/*,*--empty"); see
  /// Registry::MatchStories. Empty or "*" selects every story.
  std::string filter = "*";
  /// The modes for stories that name none of their own. Empty: the host's DefaultMode alone.
  std::vector<Mode> modes{};
  /// Tests every story in `modes`, also those with their own modes (StoryEntry::modes): for
  /// modes the user asked for explicitly.
  bool ignore_story_modes = false;
  /// The checks to run on each render, in this order; a kind listed twice runs once.
  std::vector<TestKind> kinds{TestKind::kSmoke, TestKind::kSnapshot};
  /// Writes missing baselines and replaces changed ones instead of failing (kUpdated).
  /// Baselines that pass within their tolerance are left alone, so updates do not churn.
  bool update_baselines = false;
  /// Stops after the first case that fails, misses its baseline or has an error.
  bool fail_fast = false;
  /// Where snapshot cases leave their evidence: `<output_dir>/<story-id>/<mode-id>.actual.png`
  /// for a failed or missing case and `.diff.png` for a changed image. Empty writes nothing.
  std::filesystem::path output_dir{};
};

/// Called with each case as soon as it is finished, in run order; for progress output.
using TestCaseCallback = std::function<void(const TestCaseResult&)>;

/// Runs the smoke and snapshot checks over the stories of a registry. Each selected story is
/// rendered once per mode (RenderStory, a fresh session each time) and every kind is checked on
/// that render. Stories run in registry order, modes in the order TestModesFor gives, kinds in
/// the order of TestRunOptions::kinds, so a run's cases are always in the same order.
///
/// Problems never abort a run: a story that throws, a mode the host does not support or an
/// unreadable baseline become cases with status kFailed or kError, and the next case runs.
class TestRunner {
 public:
  /// `registry` and `adapter` must outlive the runner. A null adapter draws the stories with
  /// harness::DefaultHostAdapter. `defaults` are the project's diff options, which each story's
  /// SnapshotOptions refine.
  TestRunner(const Registry& registry, HostAdapter* adapter, SnapshotStore store,
             DiffOptions defaults);

  /// Runs every case `options` selects; `on_case` (when set) sees each one as it finishes.
  [[nodiscard]] TestRunResult Run(const TestRunOptions& options,
                                  const TestCaseCallback& on_case = {}) const;

  /// The baselines this runner compares with.
  [[nodiscard]] const SnapshotStore& Store() const noexcept { return store_; }
  /// The values the host supports on each axis; story modes are read against them.
  [[nodiscard]] const ModeSpace& Modes() const noexcept { return space_; }

 private:
  const Registry* registry_;
  HostAdapter* adapter_;
  SnapshotStore store_;
  DiffOptions defaults_;
  ModeSpace space_;
};

/// The options a story's snapshot is compared with: `defaults` with every field the story's
/// SnapshotOptions set replacing the project's value.
[[nodiscard]] DiffOptions EffectiveDiffOptions(const DiffOptions& defaults,
                                               const SnapshotOptions& story);

/// The modes `story` is tested in: its own mode expressions expanded against `space`
/// (ExpandModeMatrix), unless it has none or `options` ignores them, in which case
/// `options.modes`, or DefaultMode(space) when that is empty. Modes with the same ModeId (which
/// would share a baseline) are kept once, the first wins. Fails when the story's expressions do not
/// parse.
[[nodiscard]] Expected<std::vector<Mode>> TestModesFor(const StoryEntry& story,
                                                       const TestRunOptions& options,
                                                       const ModeSpace& space);

/// Renders `story` in `mode` as its snapshot test does: its own args and background, with
/// `adapter` (null: the harness's default one). The runner renders through it, and so do diff
/// and baseline acceptance, so they judge and accept the image the test compares.
[[nodiscard]] Expected<harness::RenderOutput> RenderForSnapshot(const StoryEntry& story,
                                                                const Mode& mode,
                                                                HostAdapter* adapter);

}  // namespace dsb::snapshot
