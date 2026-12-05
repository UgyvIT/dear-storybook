#pragma once

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/mcp/prompt.h"

#include "method_table.h"

namespace dsb::mcp {

/// prompts/list: every prompt with its arguments, in registration order.
[[nodiscard]] MethodResult ListPrompts(const RequestContext& context,
                                       const PromptRegistry& prompts);

/// prompts/get. Fails with kInvalidParams for a missing or unknown name, arguments that are
/// not an object of strings, an unknown argument or a missing required one; then renders the
/// prompt and reports its errors as ToRpcError maps them.
[[nodiscard]] MethodResult GetPrompt(const RequestContext& context, const PromptRegistry& prompts);

}  // namespace dsb::mcp
