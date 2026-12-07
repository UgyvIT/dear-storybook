#pragma once

#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"

namespace dsb::mcp_tools {

/// The required string argument `key`, which must not be empty.
[[nodiscard]] Expected<std::string> RequiredId(const JsonObjectReader& arguments,
                                               std::string_view key);

}  // namespace dsb::mcp_tools
