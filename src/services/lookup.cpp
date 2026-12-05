#include "lookup.h"

#include <format>
#include <string>
#include <vector>

#include "dsb/base/suggest.h"

namespace dsb::services {
namespace {

enum class Kinds { kStories, kComponents, kBoth };

std::vector<std::string_view> KnownIds(const Registry& registry, Kinds kinds) {
  std::vector<std::string_view> ids;
  for (const ComponentEntry* component : registry.Components()) {
    if (kinds != Kinds::kStories) {
      ids.emplace_back(component->id);
    }
    if (kinds != Kinds::kComponents) {
      for (const StoryEntry& story : component->stories) {
        ids.emplace_back(story.id);
      }
    }
  }
  return ids;
}

Unexpected<Error> NotFound(const Registry& registry, std::string_view what, std::string_view id,
                           Kinds kinds) {
  std::string message = std::format("Unknown {} '{}'", what, id);
  const std::vector<std::string_view> known = KnownIds(registry, kinds);
  if (const auto closest = SuggestClosest(id, known)) {
    message += std::format("; did you mean '{}'?", *closest);
  }
  return Unexpected(Error{
      .code = ErrorCode::kNotFound, .message = std::move(message), .context = std::string(id)});
}

}  // namespace

Expected<const StoryEntry*> FindStory(const Registry& registry, std::string_view story_id) {
  if (const StoryEntry* story = registry.FindStory(story_id)) {
    return story;
  }
  return NotFound(registry, "story", story_id, Kinds::kStories);
}

Expected<const ComponentEntry*> FindComponent(const Registry& registry,
                                              std::string_view id_or_title) {
  if (const ComponentEntry* component = registry.FindComponent(id_or_title)) {
    return component;
  }
  return NotFound(registry, "component", id_or_title, Kinds::kComponents);
}

Expected<StoryOrComponent> FindStoryOrComponent(const Registry& registry, std::string_view id) {
  if (const StoryEntry* story = registry.FindStory(id)) {
    return StoryOrComponent{.story = story, .component = story->component};
  }
  if (const ComponentEntry* component = registry.FindComponent(id)) {
    return StoryOrComponent{.story = nullptr, .component = component};
  }
  return NotFound(registry, "story or component", id, Kinds::kBoth);
}

}  // namespace dsb::services
