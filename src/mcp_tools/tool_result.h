#pragma once

#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/mcp/tool.h"
#include "dsb/services/dto_json.h"

namespace dsb::mcp_tools {

/// The tool result of a service call: its JSON form as structuredContent, or an error result
/// the model can read and correct its call from (an unknown id names the closest one).
template <class T>
[[nodiscard]] mcp::ToolResult ResultOf(const Expected<T>& value) {
  if (!value) {
    return mcp::ToolResult::Failure(value.error());
  }
  return mcp::ToolResult::Success(Json(*value));
}

}  // namespace dsb::mcp_tools
