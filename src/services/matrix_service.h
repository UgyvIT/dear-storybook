#pragma once

#include <cstdint>
#include <span>
#include <string>

#include "dsb/base/expected.h"
#include "dsb/core/host_adapter.h"
#include "dsb/core/registry.h"
#include "dsb/harness/contact_sheet.h"
#include "dsb/image/image.h"
#include "dsb/services/dto.h"

namespace dsb::services {

/// See WorkbenchService::RenderMatrix. `default_modes` apply to stories without their own
/// test modes when the params name no modes.
[[nodiscard]] Expected<MatrixResult> RenderModeMatrix(const Registry& registry,
                                                      HostAdapter& adapter,
                                                      std::span<const std::string> default_modes,
                                                      const MatrixParams& params);

/// Adds the pixels of `image`, the next cell of a contact sheet, to `covered`; fails once the
/// cells cover more than `limit`, as no sheet can hold them then.
[[nodiscard]] Expected<void> CountCellPixels(std::uint64_t& covered, const Image& image,
                                             std::uint64_t limit = harness::kMaxContactSheetPixels);

}  // namespace dsb::services
