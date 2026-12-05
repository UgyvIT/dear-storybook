#include "list_service.h"

#include "dsb/base/glob.h"

namespace dsb::services {

ComponentSummary SummarizeComponent(const ComponentEntry& component) {
  return {.id = component.id,
          .title = component.title,
          .category = component.category,
          .name = component.name,
          .doc = component.doc,
          .story_count = static_cast<int>(component.stories.size())};
}

StorySummary SummarizeStory(const StoryEntry& story) {
  return {.id = story.id,
          .component = story.component != nullptr ? story.component->id : std::string(),
          .name = story.name,
          .has_play = static_cast<bool>(story.play)};
}

ListComponentsResult ListComponents(const Registry& registry, const ListFilter& filter) {
  ListComponentsResult result;
  for (const ComponentEntry* component : registry.Components()) {
    if (GlobMatchAny(filter.pattern, component->id)
        || GlobMatchAny(filter.pattern, component->title)) {
      result.components.push_back(SummarizeComponent(*component));
    }
  }
  return result;
}

ListStoriesResult ListStories(const Registry& registry, const ListFilter& filter) {
  ListStoriesResult result;
  for (const StoryEntry* story : registry.MatchStories(filter.pattern)) {
    result.stories.push_back(SummarizeStory(*story));
  }
  return result;
}

}  // namespace dsb::services
