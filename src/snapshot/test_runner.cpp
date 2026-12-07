#include "dsb/snapshot/test_runner.h"

#include <algorithm>
#include <chrono>
#include <ratio>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/core/mode_parser.h"
#include "dsb/harness/default_host_adapter.h"
#include "dsb/harness/render_story.h"
#include "dsb/snapshot/evidence.h"

#include "smoke_check.h"
#include "snapshot_check.h"

namespace dsb::snapshot {
namespace {

using Clock = std::chrono::steady_clock;

double MillisecondsSince(Clock::time_point start) {
  return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

std::vector<TestKind> UniqueKinds(std::span<const TestKind> kinds) {
  std::vector<TestKind> unique;
  for (const TestKind kind : kinds) {
    if (std::ranges::find(unique, kind) == unique.end()) {
      unique.push_back(kind);
    }
  }
  return unique;
}

// Collects the cases of a run: counts them, reports each one, and stops the run for fail-fast.
class CaseRecorder {
 public:
  CaseRecorder(TestRunResult& result, const TestCaseCallback& on_case, bool fail_fast)
      : result_(&result), on_case_(&on_case), fail_fast_(fail_fast) {}

  // Asked before any further work. False once fail-fast has seen a problem; the run then counts
  // as stopped early, because there was more to do.
  [[nodiscard]] bool MayContinue() {
    if (stop_requested_) {
      result_->stopped_early = true;
    }
    return !stop_requested_;
  }

  void Record(TestCaseResult result) {
    if (*on_case_) {
      (*on_case_)(result);
    }
    stop_requested_ = stop_requested_ || (fail_fast_ && IsProblem(result.status));
    result_->Add(std::move(result));
  }

 private:
  TestRunResult* result_;
  const TestCaseCallback* on_case_;
  bool fail_fast_;
  bool stop_requested_ = false;
};

// What every story of one run shares.
struct RunContext {
  HostAdapter* adapter = nullptr;
  const ModeSpace* space = nullptr;
  const TestRunOptions* options = nullptr;
  const SnapshotChecker* checker = nullptr;
  std::vector<TestKind> kinds{};
  CaseRecorder* recorder = nullptr;
};

TestCaseResult CaseOf(const StoryEntry& story) {
  TestCaseResult result;
  result.story_id = story.id;
  result.story_path = story.Path();
  return result;
}

// One case per kind, all with the same error: for a story or mode that cannot be tested. A mode
// that has an id loses the images an earlier run left for it, as one that is checked does; the
// modes of a story whose modes cannot be read are not known.
void RecordErrors(const RunContext& run, const TestCaseResult& base, const std::string& message) {
  if (!base.mode_id.empty() && run.recorder->MayContinue()) {
    RemoveEvidence(run.options->output_dir, base.story_id, base.mode_id);
  }
  for (const TestKind kind : run.kinds) {
    if (!run.recorder->MayContinue()) {
      return;
    }
    TestCaseResult result = base;
    result.kind = kind;
    result.status = TestStatus::kError;
    result.message = message;
    run.recorder->Record(std::move(result));
  }
}

// Checks every kind on one render. The render time is charged to the first case.
void CheckKinds(const RunContext& run, const StoryEntry& story, const TestCaseResult& base,
                const Expected<harness::RenderOutput>& render, double render_ms) {
  double carried_ms = render_ms;
  for (const TestKind kind : run.kinds) {
    if (!run.recorder->MayContinue()) {
      return;
    }
    const Clock::time_point start = Clock::now();
    TestCaseResult result = base;
    result.kind = kind;
    if (kind == TestKind::kSmoke) {
      CheckSmoke(render, result);
    } else {
      run.checker->Check(story, render, result);
    }
    result.duration_ms = carried_ms + MillisecondsSince(start);
    carried_ms = 0.0;
    run.recorder->Record(std::move(result));
  }
}

void RunMode(const RunContext& run, const StoryEntry& story, const Mode& mode) {
  TestCaseResult base = CaseOf(story);
  base.mode_id = ModeId(mode);
  base.mode = FormatMode(mode, *run.space);
  if (Expected<void> valid = ValidateMode(mode, *run.space); !valid) {
    RecordErrors(run, base, "The host does not support this mode: " + valid.error().message);
    return;
  }
  if (!run.recorder->MayContinue()) {
    return;
  }
  const Clock::time_point start = Clock::now();
  const Expected<harness::RenderOutput> render = RenderForSnapshot(story, mode, run.adapter);
  CheckKinds(run, story, base, render, MillisecondsSince(start));
}

void RunStory(const RunContext& run, const StoryEntry& story) {
  const Expected<std::vector<Mode>> modes = TestModesFor(story, *run.options, *run.space);
  if (!modes) {
    TestCaseResult base = CaseOf(story);
    base.mode = Join(story.modes, "; ");
    RecordErrors(run, base, "Cannot read the story's modes: " + modes.error().message);
    return;
  }
  for (const Mode& mode : *modes) {
    RunMode(run, story, mode);
  }
}

ModeSpace SpaceOf(const HostAdapter* adapter) {
  return adapter != nullptr ? adapter->Modes() : harness::DefaultHostAdapter().Modes();
}

}  // namespace

TestRunner::TestRunner(const Registry& registry, HostAdapter* adapter, SnapshotStore store,
                       DiffOptions defaults)
    : registry_(&registry),
      adapter_(adapter),
      store_(std::move(store)),
      defaults_(defaults),
      space_(SpaceOf(adapter)) {}

TestRunResult TestRunner::Run(const TestRunOptions& options,
                              const TestCaseCallback& on_case) const {
  const Clock::time_point start = Clock::now();
  TestRunResult result;
  CaseRecorder recorder(result, on_case, options.fail_fast);
  const SnapshotChecker checker(store_, {.defaults = defaults_,
                                         .update_baselines = options.update_baselines,
                                         .output_dir = options.output_dir});
  const RunContext run{.adapter = adapter_,
                       .space = &space_,
                       .options = &options,
                       .checker = &checker,
                       .kinds = UniqueKinds(options.kinds),
                       .recorder = &recorder};
  if (!run.kinds.empty()) {
    for (const StoryEntry* story : registry_->MatchStories(options.filter)) {
      if (!recorder.MayContinue()) {
        break;
      }
      RunStory(run, *story);
    }
  }
  result.duration_ms = MillisecondsSince(start);
  return result;
}

}  // namespace dsb::snapshot
