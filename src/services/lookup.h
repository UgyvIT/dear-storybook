#pragma once

#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/core/registry.h"

namespace dsb::services {

// Registry lookups that fail with kNotFound, the unknown id as context and the closest known
// id as a "did you mean" hint, so a typo can be corrected from the error alone.

[[nodiscard]] Expected<const StoryEntry*> FindStory(const Registry& registry,
                                                    std::string_view story_id);

/// By id or exact title.
[[nodiscard]] Expected<const ComponentEntry*> FindComponent(const Registry& registry,
                                                            std::string_view id_or_title);

/// A story by id, else a component by id or title. The hint considers both.
struct StoryOrComponent {
  const StoryEntry* story = nullptr;          ///< Set when a story matched.
  const ComponentEntry* component = nullptr;  ///< Always set: the story's component, or the match.
};
[[nodiscard]] Expected<StoryOrComponent> FindStoryOrComponent(const Registry& registry,
                                                              std::string_view id);

}  // namespace dsb::services
