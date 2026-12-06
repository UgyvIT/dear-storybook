#pragma once

#include <string>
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

/// `zone` as the host spells it: empty for empty (the story's own background), otherwise the
/// host's background zone that equals it ASCII case-insensitively. The harness and the host
/// adapter compare zone names exactly. The error lists the zones and the closest one.
[[nodiscard]] Expected<std::string> ResolveBackground(std::string_view zone,
                                                      const ModeSpace& space);

/// The session configuration for drawing in `mode`: forced states parsed, the background
/// checked against the host's zones. `adapter` must outlive the session.
[[nodiscard]] Expected<harness::SessionConfig> ResolveSessionConfig(const Mode& mode,
                                                                    const RenderSetup& setup,
                                                                    HostAdapter& adapter);

}  // namespace dsb::services
