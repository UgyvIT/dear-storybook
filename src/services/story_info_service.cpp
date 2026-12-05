#include "story_info_service.h"

#include <format>
#include <memory>
#include <utility>

#include "dsb/core/args_instance.h"
#include "dsb/describe/cpp_snippet.h"
#include "dsb/describe/json_codec.h"
#include "dsb/describe/schema.h"

#include "list_service.h"
#include "lookup.h"

namespace dsb::services {
namespace {

Expected<std::unique_ptr<ArgsInstance>> MakeArgs(const StoryEntry& story) {
  std::unique_ptr<ArgsInstance> args = story.make_args ? story.make_args() : nullptr;
  if (!args) {
    return Unexpected(Error{.code = ErrorCode::kInternal,
                            .message = std::format("Story '{}' makes no args", story.id),
                            .context = story.id});
  }
  return args;
}

// A story's own doc, else its component's.
std::string_view Description(const StoryEntry& story) {
  if (!story.doc.empty() || story.component == nullptr) {
    return story.doc;
  }
  return story.component->doc;
}

std::vector<StorySummary> Siblings(const StoryEntry& story) {
  std::vector<StorySummary> siblings;
  for (const StoryEntry& other : story.component->stories) {
    if (&other != &story) {
      siblings.push_back(SummarizeStory(other));
    }
  }
  return siblings;
}

Expected<Json> StorySchema(const StoryEntry& story) {
  Expected<std::unique_ptr<ArgsInstance>> args = MakeArgs(story);
  if (!args) {
    return Unexpected(std::move(args).error());
  }
  return describe::BuildJsonSchema((*args)->ReflectInitial(), story.Path(), Description(story));
}

Expected<Json> ComponentSchema(const ComponentEntry& component) {
  if (component.stories.empty()) {
    return Unexpected(Error{.code = ErrorCode::kInternal,
                            .message = std::format("Component '{}' has no stories", component.id),
                            .context = component.id});
  }
  Expected<std::unique_ptr<ArgsInstance>> args = MakeArgs(component.stories.front());
  if (!args) {
    return Unexpected(std::move(args).error());
  }
  return describe::BuildJsonSchema((*args)->ReflectDefaults(), component.title, component.doc);
}

}  // namespace

Expected<StoryInfo> GetStoryInfo(const Registry& registry, std::string_view story_id,
                                 std::span<const std::string> default_modes) {
  const Expected<const StoryEntry*> found = FindStory(registry, story_id);
  if (!found) {
    return Unexpected(found.error());
  }
  const StoryEntry& story = **found;
  Expected<std::unique_ptr<ArgsInstance>> args = MakeArgs(story);
  if (!args) {
    return Unexpected(std::move(args).error());
  }
  const describe::FieldTree initial = (*args)->ReflectInitial();
  const describe::FieldTree defaults = (*args)->ReflectDefaults();
  StoryInfo info;
  info.story = SummarizeStory(story);
  info.path = story.Path();
  info.doc = story.doc;
  info.component = SummarizeComponent(*story.component);
  info.schema = describe::BuildJsonSchema(initial, info.path, Description(story));
  info.args = describe::ToJson(initial);
  info.overrides = describe::ToJsonDiff(initial, defaults);
  info.snippet =
      describe::BuildCppSnippet(initial, defaults, {.function = story.component->function});
  info.siblings = Siblings(story);
  if (story.modes.empty()) {
    info.modes.assign(default_modes.begin(), default_modes.end());
  } else {
    info.modes = story.modes;
  }
  info.budget = story.budget;
  info.snapshot = story.snapshot;
  info.has_custom_render = story.has_custom_render;
  return info;
}

Expected<Json> ArgsSchema(const Registry& registry, std::string_view component_or_story_id) {
  const Expected<StoryOrComponent> found = FindStoryOrComponent(registry, component_or_story_id);
  if (!found) {
    return Unexpected(found.error());
  }
  return found->story != nullptr ? StorySchema(*found->story) : ComponentSchema(*found->component);
}

}  // namespace dsb::services
