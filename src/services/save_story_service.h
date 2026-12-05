#pragma once

#include "dsb/base/expected.h"
#include "dsb/services/dto.h"

#include "project_context.h"

namespace dsb::services {

/// See WorkbenchService::SaveStory.
[[nodiscard]] Expected<SaveStoryResult> SaveNewStory(const ProjectContext& project,
                                                     const SaveStoryParams& params);

}  // namespace dsb::services
