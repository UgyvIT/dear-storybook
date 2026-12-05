#pragma once

// Constructors for the JSON-RPC errors the server answers with, so that every handler phrases
// them the same way.

#include <cstddef>
#include <span>
#include <string>
#include <string_view>

#include "dsb/base/error.h"
#include "dsb/mcp/json_rpc.h"

namespace dsb::mcp {

/// kInvalidParams. `context`, a JSON pointer into the request such as "/params/name", is
/// reported as data.context when given.
[[nodiscard]] RpcError InvalidParams(std::string message, std::string_view context = {});

/// kInternalError: the server failed, not the client.
[[nodiscard]] RpcError InternalError(std::string message);

/// The JSON-RPC error for a failed check or lookup. Invalid arguments and unknown names are
/// the client's mistake (kInvalidParams); every other failure is the server's
/// (kInternalError). The error's context becomes data.context.
[[nodiscard]] RpcError ToRpcError(const Error& error);

/// kMethodNotFound for `method`, suggesting the closest of `available` if one is close.
[[nodiscard]] RpcError MethodNotFound(std::string_view method,
                                      std::span<const std::string_view> available);

/// The reply to a line over the transport's limit, serialized: kInvalidRequest without an id,
/// since the line was discarded unread. Logs a warning.
[[nodiscard]] std::string OversizedLineReply(std::size_t limit);

}  // namespace dsb::mcp
