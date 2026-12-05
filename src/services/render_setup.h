#pragma once

#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/core/host_adapter.h"
#include "dsb/core/mode.h"
#include "dsb/harness/session_config.h"
#include "dsb/services/dto.h"

namespace dsb::services {

/// `mode` parsed against the host's mode space, then `viewport` (when given) in place of the
/// mode's viewport. Errors name the valid values.
[[nodiscard]] Expected<Mode> ResolveMode(std::string_view mode, std::string_view viewport,
                                         const ModeSpace& space);

/// Succeeds when `zone` is empty (the story's own background) or one of the host's background
/// zones, compared ASCII case-insensitively; the error lists the zones and the closest one.
[[nodiscard]] Expected<void> CheckBackground(std::string_view zone, const ModeSpace& space);

/// The session configuration for drawing in `mode`: forced states parsed, the background
/// checked against the host's zones. `adapter` must outlive the session.
[[nodiscard]] Expected<harness::SessionConfig> ResolveSessionConfig(const Mode& mode,
                                                                    const RenderSetup& setup,
                                                                    HostAdapter& adapter);

}  // namespace dsb::services
