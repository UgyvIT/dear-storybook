#include "test_service.h"

#include <format>
#include <utility>
#include <vector>

#include "dsb/snapshot/snapshot_store.h"
#include "dsb/snapshot/test_runner.h"

#include "mode_request.h"

namespace dsb::services {

Expected<std::vector<Mode>> TestRunModes(const ProjectContext& project, const TestParams& params) {
  const Expected<bool> asks = AsksForModes(params.modes, params.axes);
  if (!asks) {
    return Unexpected(asks.error());
  }
  const ModeSpace space = project.adapter->Modes();
  if (*asks) {
    return ExpandModeMatrix(params.modes, space, params.axes);
  }
  return ExpandDefaultModes(project.config->default_modes, space);
}

Expected<snapshot::TestRunResult> RunStoryTests(const ProjectContext& project,
                                                const TestParams& params,
                                                const TestProgress& progress) {
  // Nothing to test passes no CI run: not a storybook without stories, nor a filter's typo.
  if (project.registry->StoryCount() == 0) {
    return Unexpected(Error{.code = ErrorCode::kNotFound,
                            .message = "The storybook has no stories; check that its story "
                                       "files are built into it",
                            .context = {}});
  }
  if (!params.filter.empty() && project.registry->MatchStories(params.filter).empty()) {
    return Unexpected(Error{.code = ErrorCode::kNotFound,
                            .message = std::format("No story matches '{}'", params.filter),
                            .context = params.filter});
  }
  Expected<std::vector<Mode>> modes = TestRunModes(project, params);
  if (!modes) {
    return Unexpected(std::move(modes).error());
  }
  const ProjectConfig& config = *project.config;
  const snapshot::TestRunner runner(*project.registry, project.adapter,
                                    snapshot::SnapshotStore(config.snapshot_dir), config.diff);
  return runner.Run(
      {.filter = params.filter,
       .modes = std::move(modes).value(),
       // TestRunModes has refused blank expressions, so this asks no question it has not.
       .ignore_story_modes = AsksForModes(params.modes, params.axes).value_or(false),
       .kinds = params.kinds,
       .update_baselines = params.update_baselines,
       .fail_fast = params.fail_fast,
       .output_dir = params.output_dir.empty() ? config.output_dir : params.output_dir},
      progress);
}

}  // namespace dsb::services
