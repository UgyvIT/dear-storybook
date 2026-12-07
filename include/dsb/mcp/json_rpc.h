#pragma once

// JSON-RPC 2.0 messages as MCP uses them: one JSON object per line, never batched. Parsing
// classifies a line as a request, a notification or a response and refuses everything else
// with the JSON-RPC error to answer it with; serialization produces single-line text.

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

#include <nlohmann/json.hpp>  // the messages hold JSON values

#include "dsb/base/expected.h"
#include "dsb/base/json.h"

namespace dsb::mcp {

/// Invalid JSON was received.
inline constexpr int kParseError = -32700;
/// The JSON is not a valid JSON-RPC message (wrong envelope, batch, bad id).
inline constexpr int kInvalidRequest = -32600;
/// The method does not exist or is not available.
inline constexpr int kMethodNotFound = -32601;
/// The method exists but its parameters are invalid (also: unknown tool, prompt or resource).
inline constexpr int kInvalidParams = -32602;
/// The server failed while handling a valid request.
inline constexpr int kInternalError = -32603;

/// The id of a JSON-RPC request: a string or a number, kept so that the reply echoes it. A
/// string and an integer of up to 64 bits come back exactly as sent; any other number comes
/// back as the nearest double, written its own way (1e2 as 100.0). MCP forbids null ids.
class RequestId {
 public:
  explicit RequestId(std::string id);
  explicit RequestId(std::int64_t id);

  /// The id held by `value`, or nullopt unless `value` is a string or a number.
  [[nodiscard]] static std::optional<RequestId> FromJson(const Json& value);

  /// The id as it appears on the wire.
  [[nodiscard]] const Json& ToJson() const noexcept { return value_; }

  [[nodiscard]] bool IsString() const noexcept;

  /// The id as JSON text, for logs: strings keep their quotes, so "7" and 7 stay apart.
  [[nodiscard]] std::string ToString() const;

  [[nodiscard]] bool operator==(const RequestId& other) const;

 private:
  RequestId() = default;

  Json value_;
};

/// A call that expects exactly one response with the same id.
struct Request {
  RequestId id;
  std::string method;
  /// A JSON object or array; null when the message had no params.
  Json params{};
};

/// A one-way message. It is never answered, not even with an error.
struct Notification {
  std::string method;
  /// A JSON object or array; null when the message had no params.
  Json params{};
};

/// The error member of a failed response.
struct RpcError {
  int code = kInternalError;
  /// A short, single-sentence description.
  std::string message{};
  /// Additional information for the client; left out of the message when null.
  Json data{};
};

/// The reply to a request: its result, or the error it failed with.
struct Response {
  /// The id of the request answered. Absent only on errors about a message whose id could not
  /// be read (for example malformed JSON); the message then carries no id member at all, as
  /// the MCP schema allows.
  std::optional<RequestId> id{};
  /// The result of a successful call, or the error of a failed one.
  std::variant<Json, RpcError> outcome{};

  [[nodiscard]] bool IsError() const noexcept { return std::holds_alternative<RpcError>(outcome); }
};

/// Any message that can travel in either direction.
using Message = std::variant<Request, Notification, Response>;

/// Why a line is not a valid message: the error to answer with, and the id of the offending
/// request if it could be recovered, so that the error reply can still be correlated.
struct MessageError {
  std::optional<RequestId> id{};
  RpcError error{};
};

/// A successful response to request `id`.
[[nodiscard]] Response SuccessResponse(RequestId id, Json result);

/// A failed response; `id` is empty when the request's id is unknown.
[[nodiscard]] Response ErrorResponse(std::optional<RequestId> id, RpcError error);

/// Parses one line of newline-delimited JSON-RPC. Text that is not well-formed UTF-8 or not
/// valid JSON fails with kParseError; a batch, a non-object or a malformed envelope fails with
/// kInvalidRequest. Members the envelope does not define are ignored.
[[nodiscard]] Expected<Message, MessageError> ParseMessage(std::string_view line);

/// Classifies an already parsed JSON value, with the same rules as ParseMessage.
[[nodiscard]] Expected<Message, MessageError> MessageFromJson(const Json& json);

/// The wire form of a message, with "jsonrpc": "2.0" first.
[[nodiscard]] Json ToJson(const Message& message);

/// The wire form of a message as one line of text without a line terminator. Line breaks in
/// strings are escaped, and malformed UTF-8 in strings becomes U+FFFD.
[[nodiscard]] std::string Serialize(const Message& message);

}  // namespace dsb::mcp
