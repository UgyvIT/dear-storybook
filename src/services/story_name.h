#pragma once

#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/core/registry.h"

namespace dsb::services {

/// The name of a story to save, trimmed of surrounding whitespace. Fails with
/// kInvalidArgument, the name as given as context, when nothing is left, when it is longer
/// than kMaxStoryNameBytes, not UTF-8, or holds control characters (they would break the
/// marker line and every listing).
[[nodiscard]] Expected<std::string> CheckStoryName(std::string_view name);

/// The id that a story named `name` (checked) of `component` gets. Fails with
/// kInvalidArgument, the id as context, when the component already has a story with that id
/// (naming it), and when the id cannot name baseline files (see ValidateSnapshotKey), which
/// a very long title and name can cause.
[[nodiscard]] Expected<std::string> NewStoryId(const ComponentEntry& component,
                                               std::string_view name);

}  // namespace dsb::services
