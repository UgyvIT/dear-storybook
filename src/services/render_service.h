#pragma once

#include "dsb/base/expected.h"
#include "dsb/core/host_adapter.h"
#include "dsb/core/registry.h"
#include "dsb/services/dto.h"

namespace dsb::services {

/// See WorkbenchService::Render.
[[nodiscard]] Expected<RenderResult> RenderOne(const Registry& registry, HostAdapter& adapter,
                                               const RenderParams& params);

}  // namespace dsb::services
