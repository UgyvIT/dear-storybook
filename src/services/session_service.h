#pragma once

#include <memory>

#include "dsb/base/expected.h"
#include "dsb/core/host_adapter.h"
#include "dsb/core/registry.h"
#include "dsb/harness/story_session.h"
#include "dsb/services/dto_session.h"

namespace dsb::services {

/// A live session of `params.story` drawn by `adapter`, its args overridden by `params.args`.
/// Fails for an unknown story, a mode or background the host does not offer, or args that do
/// not fit the props. The session borrows `adapter`.
[[nodiscard]] Expected<std::unique_ptr<harness::StorySession>> OpenStorySession(
    const Registry& registry, HostAdapter& adapter, const SessionParams& params);

}  // namespace dsb::services
