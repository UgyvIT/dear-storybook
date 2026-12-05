#include "tool_arguments.h"

#include <format>
#include <utility>

namespace dsb::mcp_tools {

Expected<JsonObjectReader> ReadArguments(const Json& arguments,
                                         std::span<const std::string_view> known) {
  JsonObjectReader reader(arguments);
  if (Expected<void> object = reader.RequireObject(); !object) {
    return Unexpected(std::move(object).error());
  }
  if (Expected<void> members = reader.RejectUnknownKeys(known); !members) {
    return Unexpected(std::move(members).error());
  }
  return reader;
}

Expected<std::string> RequiredId(const JsonObjectReader& arguments, std::string_view key) {
  Expected<std::string> id = arguments.RequiredString(key);
  if (id && id->empty()) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = std::format("'{}' must not be empty", key),
                            .context = arguments.PointerTo(key)});
  }
  return id;
}

}  // namespace dsb::mcp_tools
