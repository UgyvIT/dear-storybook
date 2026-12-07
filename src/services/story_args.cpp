#include "story_args.h"

#include <format>
#include <memory>
#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/describe/json_codec.h"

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

Expected<std::unique_ptr<ArgsInstance>> StoryArgsWith(const StoryEntry& story,
                                                      const Json& overrides,
                                                      describe::ReadOnly read_only) {
  Expected<std::unique_ptr<ArgsInstance>> args = MakeStoryArgs(story);
  if (!args || !describe::HasOverrides(overrides)) {
    return args;
  }
  describe::FieldTree tree = (*args)->Reflect();
  if (Expected<void> applied = describe::ApplyJson(tree, overrides, (*args)->Buffers(), read_only);
      !applied) {
    return Unexpected(std::move(applied).error());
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
