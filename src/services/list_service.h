#pragma once

#include "dsb/core/registry.h"
#include "dsb/services/dto.h"

namespace dsb::services {

/// Components whose id or title matches the filter.
[[nodiscard]] ListComponentsResult ListComponents(const Registry& registry,
                                                  const ListFilter& filter);
/// Stories whose id or path matches the filter.
[[nodiscard]] ListStoriesResult ListStories(const Registry& registry, const ListFilter& filter);

[[nodiscard]] ComponentSummary SummarizeComponent(const ComponentEntry& component);
[[nodiscard]] StorySummary SummarizeStory(const StoryEntry& story);

}  // namespace dsb::services
