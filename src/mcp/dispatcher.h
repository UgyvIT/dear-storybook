#pragma once

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/mcp/json_rpc.h"

#include "method_table.h"

namespace dsb::mcp {

/// Answers one request, in this order:
/// 1. params must be an object (or absent): kInvalidParams otherwise;
/// 2. a stateless request must name a supported version: kUnsupportedProtocolVersion;
/// 3. the method must exist and be available: kMethodNotFound, with a suggestion;
/// 4. the handler runs; any exception it throws becomes kInternalError;
/// 5. the result gains "resultType": "complete", the caching hints of a cacheable result
///    (ttlMs 0, cacheScope "private") and `server_info` under _meta.
[[nodiscard]] Response Dispatch(const MethodTable& methods, Request request,
                                const Json& server_info);

}  // namespace dsb::mcp
