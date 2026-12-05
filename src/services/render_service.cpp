#include "render_service.h"

#include <utility>

#include "dsb/core/mode_parser.h"
#include "dsb/harness/render_story.h"
#include "dsb/image/ops.h"

#include "lookup.h"
#include "render_setup.h"

namespace dsb::services {

Expected<RenderResult> RenderOne(const Registry& registry, HostAdapter& adapter,
                                 const RenderParams& params) {
  const Expected<const StoryEntry*> story = FindStory(registry, params.story);
  if (!story) {
    return Unexpected(story.error());
  }
  const ModeSpace space = adapter.Modes();
  const Expected<Mode> mode = ResolveMode(params.mode, params.setup.viewport, space);
  if (!mode) {
    return Unexpected(mode.error());
  }
  Expected<harness::SessionConfig> config = ResolveSessionConfig(*mode, params.setup, adapter);
  if (!config) {
    return Unexpected(std::move(config).error());
  }
  Expected<harness::RenderOutput> output = harness::RenderStory(
      {.story = *story, .config = std::move(config).value(), .args = params.setup.args});
  if (!output) {
    return Unexpected(std::move(output).error());
  }
  RenderResult result{.story = (*story)->id,
                      .mode = FormatMode(*mode, space),
                      .image = std::move(output->image),
                      .metrics = output->metrics,
                      .logs = std::move(output->logs),
                      .actions = std::move(output->actions),
                      .args = std::move(output->args)};
  if (params.max_image_side > 0) {
    result.image = DownscaleToFit(result.image, params.max_image_side);
  }
  return result;
}

}  // namespace dsb::services
