#pragma once

#include "dsb/base/expected.h"
#include "dsb/services/dto.h"

#include "project_context.h"

namespace dsb::services {

/// See WorkbenchService::Diff.
[[nodiscard]] Expected<DiffReport> DiffWithBaseline(const ProjectContext& project,
                                                    const DiffParams& params);

}  // namespace dsb::services
