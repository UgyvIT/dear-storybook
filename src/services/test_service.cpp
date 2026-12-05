#include "test_service.h"

#include <format>
#include <utility>

#include "dsb/snapshot/snapshot_store.h"
#include "dsb/snapshot/test_runner.h"

namespace dsb::services {
namespace {

bool HasAxes(const ModeAxisLists& axes) {
  return !axes.themes.empty() || !axes.accents.empty() || !axes.densities.empty()
         || !axes.locales.empty() || !axes.scales.empty() || !axes.viewports.empty();
}

bool AsksForModes(const TestParams& params) {
  return !params.modes.empty() || HasAxes(params.axes);
}

}  // namespace

Expected<std::vector<Mode>> TestRunModes(const ProjectContext& project, const TestParams& params) {
  const ModeSpace space = project.adapter->Modes();
  if (AsksForModes(params)) {
    return ExpandModeMatrix(params.modes, space, params.axes);
  }
  return ExpandModeMatrix(project.config->default_modes, space);
}

Expected<snapshot::TestRunResult> RunStoryTests(const ProjectContext& project,
                                                const TestParams& params,
                                                const TestProgress& progress) {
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
       .ignore_story_modes = AsksForModes(params),
       .kinds = params.kinds,
       .update_baselines = params.update_baselines,
       .fail_fast = params.fail_fast,
       .output_dir = params.output_dir.empty() ? config.output_dir : params.output_dir},
      progress);
}

}  // namespace dsb::services
