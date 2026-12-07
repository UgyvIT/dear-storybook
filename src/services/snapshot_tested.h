#pragma once

#include "dsb/base/expected.h"
#include "dsb/core/registry.h"

namespace dsb::services {

/// Fails with kFailedPrecondition, giving the story's reason, when the story is not
/// snapshot-tested: it has no baseline to accept or compare with.
[[nodiscard]] Expected<void> CheckSnapshotTested(const StoryEntry& story);

}  // namespace dsb::services
