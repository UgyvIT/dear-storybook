#pragma once

#include "dsb/base/expected.h"
#include "dsb/services/dto.h"

#include "project_context.h"

namespace dsb::services {

/// See WorkbenchService::AcceptBaseline.
[[nodiscard]] Expected<BaselineResult> AcceptStoryBaseline(const ProjectContext& project,
                                                           const AcceptBaselineParams& params);

}  // namespace dsb::services
