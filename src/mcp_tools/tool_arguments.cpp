#include "tool_arguments.h"

#include <format>
#include <string>
#include <string_view>

namespace dsb::mcp_tools {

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
