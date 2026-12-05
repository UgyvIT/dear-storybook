#pragma once

#include <string>
#include <string_view>

namespace dsb {

/// Broad category of a failure. Front ends map it to exit codes (CLI) or error payloads (MCP).
enum class ErrorCode {
  kInvalidArgument,
  kNotFound,
  kParse,
  kIo,
  kUnsupported,
  kFailedPrecondition,
  kInternal,
  kTimeout,
};

/// Stable snake_case name of an error code, e.g. "not_found". Used in machine-readable output.
[[nodiscard]] std::string_view ErrorCodeName(ErrorCode code) noexcept;

/// A recoverable failure: what went wrong, in words a user or an agent can act on, and where.
struct Error {
  ErrorCode code = ErrorCode::kInternal;
  /// Human-readable description, e.g. "Unknown story 'display-badge--x'".
  std::string message{};
  /// Optional location of the problem: a JSON pointer, a file path, a story id.
  std::string context{};

  /// "<code name>: <message>" followed by " (at <context>)" when a context is present.
  [[nodiscard]] std::string ToString() const;

  bool operator==(const Error&) const = default;
};

}  // namespace dsb
