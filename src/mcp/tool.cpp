#include "dsb/mcp/tool.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "wire_json.h"

namespace dsb::mcp {
namespace {

constexpr std::size_t kMaxToolNameLength = 128;

bool IsToolNameCharacter(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'
         || c == '-' || c == '.';
}

Expected<void> CheckName(std::string_view name) {
  if (name.empty() || name.size() > kMaxToolNameLength
      || !std::ranges::all_of(name, IsToolNameCharacter)) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("Invalid tool name '{}': use 1 to {} characters from A-Z, a-z, "
                                 "0-9, '_', '-' and '.'",
                                 name, kMaxToolNameLength),
                     std::string(name));
  }
  return {};
}

Expected<void> CheckSchemas(const Tool& tool) {
  const Json& input = tool.input_schema;
  if (!input.is_null() && (!input.is_object() || input.value("type", Json()) != "object")) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("The input schema of tool '{}' must be an object schema "
                                 "(\"type\": \"object\")",
                                 tool.name),
                     tool.name);
  }
  if (!tool.output_schema.is_null() && !tool.output_schema.is_object()) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("The output schema of tool '{}' must be a JSON object", tool.name),
                     tool.name);
  }
  return {};
}

}  // namespace

ToolResult ToolResult::Success(Json structured, std::vector<ContentBlock> extra_content) {
  return ToolResult{.structured = std::move(structured), .extra_content = std::move(extra_content)};
}

ToolResult ToolResult::Failure(const Error& error) {
  return ToolResult{.structured = {{"error", ErrorJson(error)}}, .is_error = true};
}

ToolError::ToolError(Error error)
    : std::runtime_error(error.message), error_(std::make_shared<const Error>(std::move(error))) {}

ToolError::ToolError(ErrorCode code, std::string message, std::string context)
    : ToolError(Error{.code = code, .message = std::move(message), .context = std::move(context)}) {
}

Expected<void> ToolRegistry::Add(Tool tool) {
  if (Expected<void> name = CheckName(tool.name); !name) {
    return name;
  }
  if (Find(tool.name) != nullptr) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("A tool named '{}' is already registered", tool.name), tool.name);
  }
  if (!tool.handler) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("Tool '{}' has no handler", tool.name), tool.name);
  }
  if (Expected<void> schemas = CheckSchemas(tool); !schemas) {
    return schemas;
  }
  tools_.push_back(std::move(tool));
  return {};
}

const Tool* ToolRegistry::Find(std::string_view name) const {
  const auto it = std::ranges::find(tools_, name, &Tool::name);
  return it == tools_.end() ? nullptr : &*it;
}

std::vector<std::string_view> ToolRegistry::Names() const {
  std::vector<std::string_view> names;
  names.reserve(tools_.size());
  for (const Tool& tool : tools_) {
    names.emplace_back(tool.name);
  }
  return names;
}

}  // namespace dsb::mcp
