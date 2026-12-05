#pragma once

#include <string_view>

#include <nlohmann/json.hpp>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/mcp/tool.h"

#include "method_table.h"

namespace dsb::mcp {

/// tools/list: every tool, in registration order.
[[nodiscard]] MethodResult ListTools(const RequestContext& context, const ToolRegistry& tools);

/// tools/call. A missing or unknown name and arguments that are not an object fail with
/// kInvalidParams. Whatever the tool reports, including a ToolError it throws, becomes a
/// normal result (isError for failures), so that the model can read it and correct its call.
/// Other exceptions escape to the dispatcher, which answers kInternalError.
[[nodiscard]] MethodResult CallTool(const RequestContext& context, const ToolRegistry& tools);

/// The tools/list entry describing `tool`.
[[nodiscard]] Json ToolJson(const Tool& tool);

/// The CallToolResult for `result` of the tool `name`. Fails with kInternalError if the tool
/// broke its contract by returning structured content that is not a JSON object.
[[nodiscard]] MethodResult CallToolResultJson(std::string_view name, const ToolResult& result);

}  // namespace dsb::mcp
