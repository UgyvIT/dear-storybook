#pragma once

#include <span>
#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"

namespace dsb::mcp_tools {

/// The reader of a tool's arguments after checking that every member is one of `known`. A
/// misspelt argument is refused, naming the closest known one, rather than silently ignored:
/// the model would otherwise believe it had set it. `arguments` must outlive the reader.
[[nodiscard]] Expected<JsonObjectReader> ReadArguments(const Json& arguments,
                                                       std::span<const std::string_view> known);

/// The required string argument `key`, which must not be empty.
[[nodiscard]] Expected<std::string> RequiredId(const JsonObjectReader& arguments,
                                               std::string_view key);

}  // namespace dsb::mcp_tools
