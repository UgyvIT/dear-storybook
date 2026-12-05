#pragma once

// A glance at a JSON-RPC line: what kind of message it is and the few members a proxy routes
// by, without building the rest. A response carrying a large image is tokenized but not kept.

#include <string>
#include <string_view>

#include <nlohmann/json.hpp>  // LinePeek holds the id as JSON

#include "dsb/base/json.h"

namespace dsb::mcp {

struct LinePeek {
  enum class Kind {
    kRequest,       ///< method and id
    kNotification,  ///< method, no id
    kResponse,      ///< id with result or error, no method
    kInvalid,       ///< not JSON, not an object, or none of the above
  };
  Kind kind = Kind::kInvalid;
  /// A request's or response's id, as sent; null otherwise.
  Json id{};
  /// A request's or notification's method.
  std::string method{};
  /// For tools/call, the tool's name (params.name); empty otherwise.
  std::string tool{};
};

/// The kind and routing members of `line`. Never throws; malformed input is kInvalid.
[[nodiscard]] LinePeek PeekLine(std::string_view line);

}  // namespace dsb::mcp
