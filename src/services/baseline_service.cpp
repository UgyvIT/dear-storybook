#include "baseline_service.h"

#include <format>
#include <utility>

#include "dsb/core/mode_parser.h"
#include "dsb/snapshot/evidence.h"
#include "dsb/snapshot/snapshot_store.h"
#include "dsb/snapshot/test_runner.h"

#include "confinement.h"
#include "lookup.h"
#include "mode_request.h"
#include "snapshot_tested.h"

namespace dsb::services {
namespace {

Expected<void> CheckAcceptable(const StoryEntry& story, const AcceptBaselineParams& params) {
  if (IsBlankModeEntry(params.mode)) {  // " " would be read as the default mode
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = "A baseline belongs to one mode; name it (e.g. \"dark\")",
                            .context = story.id});
  }
  return CheckSnapshotTested(story);
}

// Writes `image` unless the baseline already holds exactly it.
Expected<void> Store(const snapshot::SnapshotStore& store, const Image& image,
                     BaselineResult& result) {
  const Expected<Image> previous = store.Load(result.story, result.mode_id);
  result.had_baseline = previous || previous.error().code != ErrorCode::kNotFound;
  result.changed = !previous || *previous != image;
  if (!result.changed) {
    return {};
  }
  return store.Save(result.story, result.mode_id, image);
}

}  // namespace

Expected<BaselineResult> AcceptStoryBaseline(const ProjectContext& project,
                                             const AcceptBaselineParams& params) {
  const Expected<const StoryEntry*> found = FindStory(*project.registry, params.story);
  if (!found) {
    return Unexpected(found.error());
  }
  const StoryEntry& story = **found;
  if (Expected<void> acceptable = CheckAcceptable(story, params); !acceptable) {
    return Unexpected(std::move(acceptable).error());
  }
  const ModeSpace space = project.adapter->Modes();
  const Expected<Mode> mode = ParseMode(params.mode, space);
  if (!mode) {
    return Unexpected(mode.error());
  }
  const Expected<harness::RenderOutput> render =
      snapshot::RenderForSnapshot(story, *mode, project.adapter);
  if (!render) {
    return Unexpected(render.error());
  }
  BaselineResult result{.story = story.id,
                        .mode = FormatMode(*mode, space),
                        .mode_id = ModeId(*mode),
                        .width = render->image.Width(),
                        .height = render->image.Height()};
  if (render->image.Empty()) {
    return Unexpected(
        Error{.code = ErrorCode::kFailedPrecondition,
              .message = std::format("'{}' drew nothing in mode '{}'; there is no image to accept",
                                     story.id, result.mode),
              .context = story.id});
  }
  const ProjectConfig& config = *project.config;
  const snapshot::SnapshotStore store(config.snapshot_dir);
  result.path = store.PathFor(story.id, result.mode_id);
  if (Expected<void> inside = EnsureWithin(config.snapshot_dir, result.path); !inside) {
    return Unexpected(std::move(inside).error());
  }
  if (Expected<void> stored = Store(store, render->image, result); !stored) {
    return Unexpected(std::move(stored).error());
  }
  snapshot::RemoveEvidence(config.output_dir, story.id, result.mode_id);
  return result;
}

}  // namespace dsb::services
