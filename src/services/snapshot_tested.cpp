#include "snapshot_tested.h"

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

}  // namespace dsb::services
