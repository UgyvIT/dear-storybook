#pragma once

#include <span>
#include <string>

#include "dsb/base/expected.h"
#include "dsb/core/host_adapter.h"
#include "dsb/core/registry.h"
#include "dsb/services/dto.h"

namespace dsb::services {

/// See WorkbenchService::RenderMatrix. `default_modes` apply to stories without their own
/// test modes when the params name no modes.
[[nodiscard]] Expected<MatrixResult> RenderModeMatrix(const Registry& registry,
                                                      HostAdapter& adapter,
                                                      std::span<const std::string> default_modes,
                                                      const MatrixParams& params);

}  // namespace dsb::services
