#include "tools_handler.h"

#include <format>
#include <string>
#include <string_view>
#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/base/log.h"

#include "params.h"
#include "rpc_errors.h"
#include "wire_json.h"

namespace dsb::mcp {
namespace {

Json AnnotationsJson(const ToolAnnotations& annotations) {
  return {{"readOnlyHint", annotations.read_only},
          {"destructiveHint", annotations.destructive},
          {"idempotentHint", annotations.idempotent},
          {"openWorldHint", annotations.open_world}};
}

Json NoArgumentsSchema() {
  return {{"type", "object"}, {"additionalProperties", false}};
}

ToolResult Run(const Tool& tool, const Json& arguments) {
  try {
    return tool.handler(arguments);
  } catch (const ToolError& error) {
    LogDebug("mcp", "Tool '{}' failed: {}", tool.name, error.Details().ToString());
    return ToolResult::Failure(error.Details());
  }
}

// The tools/list entry describing `tool`.
Json ToolJson(const Tool& tool) {
  Json json = Json::object();
  json["name"] = tool.name;
  SetIfNotEmpty(json, "title", tool.title);
  SetIfNotEmpty(json, "description", tool.description);
  json["inputSchema"] = tool.input_schema.is_null() ? NoArgumentsSchema() : tool.input_schema;
  if (!tool.output_schema.is_null()) {
    json["outputSchema"] = tool.output_schema;
  }
  json["annotations"] = AnnotationsJson(tool.annotations);
  return json;
}

// The CallToolResult for `result` of the tool `name`. Fails with kInternalError if the tool
// broke its contract by returning structured content that is not a JSON object.
MethodResult CallToolResultJson(std::string_view name, const ToolResult& result) {
  const Json& structured = result.structured;
  if (!structured.is_null() && !structured.is_object()) {
    return Unexpected(InternalError(
        std::format("Tool '{}' returned structured content that is not a JSON object", name)));
  }
  Json content = Json::array();
  if (!structured.is_null()) {
    content.push_back(ContentBlockJson(ContentBlock::Text(DumpJson(structured))));
  }
  for (const ContentBlock& block : result.extra_content) {
    content.push_back(ContentBlockJson(block));
  }
  Json json = Json::object();
  json["content"] = std::move(content);
  if (result.is_error) {
    json["isError"] = true;
  } else if (!structured.is_null()) {
    json["structuredContent"] = structured;
  }
  return json;
}

}  // namespace

MethodResult ListTools(const RequestContext& context, const ToolRegistry& tools) {
  if (Expected<void, RpcError> cursor = RejectCursor(context); !cursor) {
    return Unexpected(std::move(cursor).error());
  }
  Json list = Json::array();
  for (const Tool& tool : tools.Tools()) {
    list.push_back(ToolJson(tool));
  }
  return Json{{"tools", std::move(list)}};
}

MethodResult CallTool(const RequestContext& context, const ToolRegistry& tools) {
  Expected<std::string, RpcError> name = RequiredString(context, "name");
  if (!name) {
    return Unexpected(std::move(name).error());
  }
  const Tool* tool = tools.Find(*name);
  if (tool == nullptr) {
    return Unexpected(UnknownName("tool", *name, tools.Names(), "/params/name"));
  }
  Expected<Json, RpcError> arguments = OptionalObject(context, "arguments");
  if (!arguments) {
    return Unexpected(std::move(arguments).error());
  }
  return CallToolResultJson(tool->name, Run(*tool, *arguments));
}

}  // namespace dsb::mcp
