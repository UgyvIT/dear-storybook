#include "snapshot_render.h"

#include <format>
#include <string>

namespace dsb::services {

Expected<void> CheckSnapshotTested(const StoryEntry& story) {
  if (!story.snapshot.skip) {
    return {};
  }
  const std::string reason =
      story.snapshot.skip_reason.empty() ? "" : std::format(" ({})", story.snapshot.skip_reason);
  return Unexpected(Error{
      .code = ErrorCode::kFailedPrecondition,
      .message =
          std::format("'{}' is not snapshot-tested{}, so it has no baseline", story.id, reason),
      .context = story.id});
}

Expected<harness::RenderOutput> RenderAsSnapshot(const ProjectContext& project,
                                                 const StoryEntry& story, const Mode& mode) {
  return harness::RenderStory(
      {.story = &story, .config = {.mode = mode, .adapter = project.adapter}});
}

}  // namespace dsb::services
