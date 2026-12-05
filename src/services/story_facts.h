#pragma once

#include <string>
#include <vector>

#include "dsb/core/registry.h"

namespace dsb::services {

/// Short Markdown phrases for what is special about a story's testing: its own test modes,
/// budget limits, snapshot settings, a play script, its own render function. Empty for a
/// story that uses every default.
[[nodiscard]] std::vector<std::string> StoryFacts(const StoryEntry& story);

}  // namespace dsb::services
