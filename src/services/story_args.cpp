#include "story_args.h"

#include <format>

namespace dsb::services {

Expected<std::unique_ptr<ArgsInstance>> MakeStoryArgs(const StoryEntry& story) {
  std::unique_ptr<ArgsInstance> args = story.make_args ? story.make_args() : nullptr;
  if (!args) {
    return Unexpected(Error{.code = ErrorCode::kInternal,
                            .message = std::format("Story '{}' makes no args", story.id),
                            .context = story.id});
  }
  return args;
}

Expected<std::unique_ptr<ArgsInstance>> MakeComponentArgs(const ComponentEntry& component) {
  if (component.stories.empty()) {
    return Unexpected(Error{.code = ErrorCode::kInternal,
                            .message = std::format("Component '{}' has no stories", component.id),
                            .context = component.id});
  }
  return MakeStoryArgs(component.stories.front());
}

}  // namespace dsb::services
