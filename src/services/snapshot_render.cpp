#include "snapshot_render.h"

namespace dsb::services {

Expected<harness::RenderOutput> RenderAsSnapshot(const ProjectContext& project,
                                                 const StoryEntry& story, const Mode& mode) {
  return harness::RenderStory(
      {.story = &story, .config = {.mode = mode, .adapter = project.adapter}});
}

}  // namespace dsb::services
