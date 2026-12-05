#pragma once

// JSON forms shared by the handlers: content blocks, errors and optional members.

#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

#include "dsb/base/error.h"
#include "dsb/base/json.h"
#include "dsb/mcp/content.h"

namespace dsb::mcp {

/// {"type": "text", "text"} or {"type": "image", "data": <base64>, "mimeType"}.
[[nodiscard]] Json ContentBlockJson(const ContentBlock& block);

/// {"code": "not_found", "message", "context"}, the context only when present: the shape in
/// which tool results describe a failure, as the CLI's JSON output does.
[[nodiscard]] Json ErrorJson(const Error& error);

/// Sets `object[key]` to `value` unless `value` is empty (MCP leaves unset strings out).
void SetIfNotEmpty(Json& object, std::string_view key, const std::string& value);

}  // namespace dsb::mcp
