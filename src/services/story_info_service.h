#pragma once

#include <span>
#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/core/registry.h"
#include "dsb/services/dto.h"

namespace dsb::services {

/// See WorkbenchService::GetStory. `default_modes` apply when the story names no modes.
[[nodiscard]] Expected<StoryInfo> GetStoryInfo(const Registry& registry, std::string_view story_id,
                                               std::span<const std::string> default_modes);

/// See WorkbenchService::Schema.
[[nodiscard]] Expected<Json> ArgsSchema(const Registry& registry,
                                        std::string_view component_or_story_id);

}  // namespace dsb::services
