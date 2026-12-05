#pragma once

#include "dsb/base/expected.h"
#include "dsb/core/mode.h"
#include "dsb/core/registry.h"
#include "dsb/harness/render_story.h"

#include "project_context.h"

namespace dsb::services {

/// Renders a story the way its snapshot test does: its own args and background, in `mode`.
/// Diff and baseline acceptance use it, so they judge and accept the image the test compares.
[[nodiscard]] Expected<harness::RenderOutput> RenderAsSnapshot(const ProjectContext& project,
                                                               const StoryEntry& story,
                                                               const Mode& mode);

}  // namespace dsb::services
