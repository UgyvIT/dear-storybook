// Classification of incoming JSON-RPC envelopes. Every refusal names the offending member, so
// a client developer can fix the message from the error alone.

#include <cstdint>
#include <format>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/utf8.h"
#include "dsb/mcp/json_rpc.h"

namespace dsb::mcp {
namespace {

// The "id" member of an envelope: absent, null, or a valid id.
struct EnvelopeId {
  std::optional<RequestId> id{};
  bool null = false;
};

MessageError Refusal(int code, std::optional<RequestId> id, std::string message) {
  return MessageError{.id = std::move(id),
                      .error = RpcError{.code = code, .message = std::move(message)}};
}

MessageError InvalidRequest(std::optional<RequestId> id, std::string message) {
  return Refusal(kInvalidRequest, std::move(id), std::move(message));
}

const Json* Member(const Json& object, std::string_view key) {
  const auto it = object.find(key);
  return it == object.end() ? nullptr : &*it;
}

Expected<EnvelopeId, MessageError> ReadId(const Json& envelope) {
  const Json* id = Member(envelope, "id");
  if (id == nullptr) {
    return EnvelopeId{};
  }
  if (id->is_null()) {
    return EnvelopeId{.null = true};
  }
  std::optional<RequestId> parsed = RequestId::FromJson(*id);
  if (!parsed) {
    return Unexpected(InvalidRequest(
        std::nullopt,
        std::format("Expected a string or a number for 'id', got {}", JsonTypeName(*id))));
  }
  return EnvelopeId{.id = std::move(parsed)};
}

// A refusal of the envelope goes under the id of a call, but not of a response (see
// ParseErrorObject).
Expected<void, MessageError> CheckVersion(const Json& envelope, const EnvelopeId& id) {
  const bool response =
      !envelope.contains("method") && (envelope.contains("result") || envelope.contains("error"));
  std::optional<RequestId> reply_id = response ? std::nullopt : id.id;
  const Json* version = Member(envelope, "jsonrpc");
  if (version == nullptr) {
    return Unexpected(InvalidRequest(std::move(reply_id), R"(Missing "jsonrpc": "2.0")"));
  }
  if (!version->is_string() || version->get_ref<const std::string&>() != "2.0") {
    return Unexpected(InvalidRequest(
        std::move(reply_id),
        std::format("Unsupported JSON-RPC version {}; expected \"2.0\"", DumpJson(*version))));
  }
  return {};
}

Expected<Message, MessageError> ParseCall(const Json& envelope, EnvelopeId id) {
  const Json& method = envelope.at("method");
  if (!method.is_string()) {
    return Unexpected(InvalidRequest(
        id.id, std::format("Expected a string for 'method', got {}", JsonTypeName(method))));
  }
  Json params;
  if (const Json* member = Member(envelope, "params"); member != nullptr && !member->is_null()) {
    if (!member->is_object() && !member->is_array()) {
      return Unexpected(
          InvalidRequest(id.id, std::format("Expected an object or an array for 'params', got {}",
                                            JsonTypeName(*member))));
    }
    params = *member;
  }
  if (id.null) {
    return Unexpected(InvalidRequest(std::nullopt, "Request ids must not be null"));
  }
  if (id.id) {
    return Request{
        .id = std::move(*id.id), .method = method.get<std::string>(), .params = std::move(params)};
  }
  return Notification{.method = method.get<std::string>(), .params = std::move(params)};
}

// Whether an integer JSON number fits in an int. Unsigned numbers compare as unsigned: one past
// the range of int64_t would wrap to a negative number through get<int64_t>.
bool FitsInInt(const Json& number) {
  if (number.is_number_unsigned()) {
    return number.get<std::uint64_t>()
           <= static_cast<std::uint64_t>(std::numeric_limits<int>::max());
  }
  const auto value = number.get<std::int64_t>();
  return value >= std::numeric_limits<int>::min() && value <= std::numeric_limits<int>::max();
}

// A response's id numbers a request of the server's own, so a refusal of a malformed response
// goes without it: under that id it would answer a request of the client's that has the same
// number.
Expected<RpcError, MessageError> ParseErrorObject(const Json& error) {
  if (!error.is_object()) {
    return Unexpected(InvalidRequest(
        std::nullopt, std::format("Expected an object for 'error', got {}", JsonTypeName(error))));
  }
  const Json* code = Member(error, "code");
  const Json* message = Member(error, "message");
  if (code == nullptr || !code->is_number_integer() || message == nullptr
      || !message->is_string()) {
    return Unexpected(
        InvalidRequest(std::nullopt, "An error needs an integer 'code' and a string 'message'"));
  }
  if (!FitsInInt(*code)) {
    return Unexpected(InvalidRequest(std::nullopt, "The error 'code' is out of range"));
  }
  RpcError parsed{.code = static_cast<int>(code->get<std::int64_t>()),
                  .message = message->get<std::string>()};
  if (const Json* data = Member(error, "data")) {
    parsed.data = *data;
  }
  return parsed;
}

Expected<Message, MessageError> ParseResponse(const Json& envelope, EnvelopeId id) {
  const Json* result = Member(envelope, "result");
  const Json* error = Member(envelope, "error");
  if (result != nullptr && error != nullptr) {
    return Unexpected(
        InvalidRequest(std::nullopt, "A response carries either 'result' or 'error'"));
  }
  if (result != nullptr) {
    if (!id.id) {
      return Unexpected(InvalidRequest(std::nullopt, "A result needs a string or number 'id'"));
    }
    return SuccessResponse(std::move(*id.id), *result);
  }
  Expected<RpcError, MessageError> parsed = ParseErrorObject(*error);
  if (!parsed) {
    return Unexpected(std::move(parsed).error());
  }
  return ErrorResponse(std::move(id.id), std::move(parsed).value());
}

}  // namespace

Expected<Message, MessageError> MessageFromJson(const Json& json) {
  if (json.is_array()) {
    return Unexpected(
        InvalidRequest(std::nullopt, "Batches are not supported; send one message per line"));
  }
  if (!json.is_object()) {
    return Unexpected(InvalidRequest(
        std::nullopt,
        std::format("Expected a JSON-RPC message object, got {}", JsonTypeName(json))));
  }
  Expected<EnvelopeId, MessageError> id = ReadId(json);
  if (!id) {
    return Unexpected(std::move(id).error());
  }
  if (Expected<void, MessageError> version = CheckVersion(json, *id); !version) {
    return Unexpected(std::move(version).error());
  }
  if (json.contains("method")) {
    return ParseCall(json, std::move(id).value());
  }
  if (json.contains("result") || json.contains("error")) {
    return ParseResponse(json, std::move(id).value());
  }
  return Unexpected(
      InvalidRequest(id->id, "Expected a 'method' (request) or a 'result' or 'error' (response)"));
}

Expected<Message, MessageError> ParseMessage(std::string_view line) {
  if (!utf8::IsValid(line)) {
    return Unexpected(
        Refusal(kParseError, std::nullopt, "Parse error: the message is not valid UTF-8"));
  }
  Expected<Json> json = ParseJson(line);
  if (!json) {
    const Error& error = json.error();
    // A number too big for a double, or nesting too deep, has no byte to point at.
    const std::string where = error.context.empty() ? "" : " at " + error.context;
    return Unexpected(
        Refusal(kParseError, std::nullopt, std::format("Parse error{}: {}", where, error.message)));
  }
  return MessageFromJson(*json);
}

}  // namespace dsb::mcp
