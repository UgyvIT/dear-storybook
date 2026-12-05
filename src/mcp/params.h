#pragma once

// Reading the params the tool, resource and prompt methods share, with uniform errors.

#include <span>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/mcp/json_rpc.h"

#include "method_table.h"

namespace dsb::mcp {

/// Fails with kInvalidParams if a list request names a cursor. Lists always come whole, so no
/// cursor this server handed out can exist.
[[nodiscard]] Expected<void, RpcError> RejectCursor(const RequestContext& context);

/// The string member `key` of the params; kInvalidParams when it is missing or not a string.
[[nodiscard]] Expected<std::string, RpcError> RequiredString(const RequestContext& context,
                                                             std::string_view key);

/// The object member `key` of the params: an empty object when it is missing or null,
/// kInvalidParams when it is not an object.
[[nodiscard]] Expected<Json, RpcError> OptionalObject(const RequestContext& context,
                                                      std::string_view key);

/// kInvalidParams for an unknown `what` (e.g. "tool") called `name`, suggesting the closest
/// of `known`; `context` is the JSON pointer of the name in the request.
[[nodiscard]] RpcError UnknownName(std::string_view what, std::string_view name,
                                   std::span<const std::string_view> known,
                                   std::string_view context);

}  // namespace dsb::mcp
