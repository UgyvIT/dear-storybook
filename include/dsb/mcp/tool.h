#pragma once

#include <functional>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>  // tools and results hold JSON values

#include "dsb/base/error.h"
#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/mcp/content.h"

namespace dsb::mcp {

/// What a tool call produced. On the wire, `structured` becomes structuredContent and, for
/// clients that read only text, also the first content block (serialized); the extra content
/// follows. An error result (is_error) carries its structured value in that text block only:
/// clients validate structuredContent against the tool's outputSchema, some even on errors,
/// and an error object would fail that check and hide the message from the model.
struct ToolResult {
  /// A JSON object, or null for a result without structured content.
  Json structured{};
  /// Blocks after the serialized structured value, such as images.
  std::vector<ContentBlock> extra_content{};
  /// The tool ran but failed; the model can read why and correct its call.
  bool is_error = false;

  /// A successful result.
  [[nodiscard]] static ToolResult Success(Json structured,
                                          std::vector<ContentBlock> extra_content = {});

  /// An error result whose structured value is {"error": {"code", "message", "context"}},
  /// the context only when present.
  [[nodiscard]] static ToolResult Failure(const Error& error);
};

/// Thrown by a tool handler to fail the call with a readable error. The server answers with
/// ToolResult::Failure(Details()); any other exception becomes a JSON-RPC internal error.
class ToolError : public std::runtime_error {
 public:
  /// Fails the call with `error`.
  explicit ToolError(Error error);
  /// Fails the call with Error{code, message, context}.
  ToolError(ErrorCode code, std::string message, std::string context = {});

  /// The error to report.
  [[nodiscard]] const Error& Details() const noexcept { return *error_; }

 private:
  std::shared_ptr<const Error> error_;  // shared, so copying the exception cannot throw
};

/// Behaviour hints for clients (MCP ToolAnnotations). They are hints, not guarantees.
struct ToolAnnotations {
  /// The tool does not change its environment.
  bool read_only = true;
  /// A change it makes may destroy data (meaningful only when not read-only).
  bool destructive = false;
  /// Repeating a call with the same arguments has no further effect.
  bool idempotent = true;
  /// The tool reaches beyond the local project (network, external systems).
  bool open_world = false;
};

/// Runs a tool. `arguments` is always a JSON object. May throw ToolError.
using ToolHandler = std::function<ToolResult(const Json& arguments)>;

/// A tool the server offers.
struct Tool {
  /// Unique name: 1 to 128 characters from A-Z, a-z, 0-9, '_', '-' and '.'.
  std::string name;
  /// Display name; left out when empty.
  std::string title{};
  /// What the tool does, for the model; left out when empty.
  std::string description{};
  /// JSON Schema of the arguments: an object schema ("type": "object"). Null means the tool
  /// takes no arguments ({"type": "object", "additionalProperties": false}).
  Json input_schema{};
  /// JSON Schema of the structured result; left out when null.
  Json output_schema{};
  /// Behaviour hints; the defaults describe a safe, read-only, local tool.
  ToolAnnotations annotations{};
  /// Runs the tool; required.
  ToolHandler handler;
};

/// The tools of a server, in registration order: tools/list reports them in that order, which
/// keeps the list deterministic for client caches and prompt caches.
class ToolRegistry {
 public:
  /// Adds `tool`. Fails with kInvalidArgument for an invalid or duplicate name, a missing
  /// handler, or an input schema that is not an object schema.
  [[nodiscard]] Expected<void> Add(Tool tool);

  /// The tool called `name`, or null.
  [[nodiscard]] const Tool* Find(std::string_view name) const;

  /// Every tool, in registration order.
  [[nodiscard]] std::span<const Tool> Tools() const noexcept { return tools_; }

  /// The tool names, in registration order.
  [[nodiscard]] std::vector<std::string_view> Names() const;

  /// Whether no tool is registered (then the tools capability is not offered).
  [[nodiscard]] bool Empty() const noexcept { return tools_.empty(); }

 private:
  std::vector<Tool> tools_;
};

}  // namespace dsb::mcp
