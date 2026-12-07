#include "dsb/mcp/json_rpc.h"

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace dsb::mcp {
namespace {

Json Envelope() {
  Json envelope = Json::object();
  envelope["jsonrpc"] = "2.0";
  return envelope;
}

Json ErrorObject(const RpcError& error) {
  Json object = Json::object();
  object["code"] = error.code;
  object["message"] = error.message;
  if (!error.data.is_null()) {
    object["data"] = error.data;
  }
  return object;
}

Json EnvelopeOf(const Request& request) {
  Json envelope = Envelope();
  envelope["id"] = request.id.ToJson();
  envelope["method"] = request.method;
  if (!request.params.is_null()) {
    envelope["params"] = request.params;
  }
  return envelope;
}

Json EnvelopeOf(const Notification& notification) {
  Json envelope = Envelope();
  envelope["method"] = notification.method;
  if (!notification.params.is_null()) {
    envelope["params"] = notification.params;
  }
  return envelope;
}

Json EnvelopeOf(const Response& response) {
  Json envelope = Envelope();
  if (response.id) {
    envelope["id"] = response.id->ToJson();
  }
  if (const RpcError* error = std::get_if<RpcError>(&response.outcome)) {
    envelope["error"] = ErrorObject(*error);
  } else {
    envelope["result"] = std::get<Json>(response.outcome);
  }
  return envelope;
}

}  // namespace

RequestId::RequestId(std::string id) : value_(std::move(id)) {}

RequestId::RequestId(std::int64_t id) : value_(id) {}

std::optional<RequestId> RequestId::FromJson(const Json& value) {
  if (!value.is_string() && !value.is_number()) {
    return std::nullopt;
  }
  RequestId id;
  id.value_ = value;
  return id;
}

bool RequestId::IsString() const noexcept {
  return value_.is_string();
}

std::string RequestId::ToString() const {
  return DumpJson(value_);
}

bool RequestId::operator==(const RequestId& other) const {
  return value_ == other.value_;
}

Response SuccessResponse(RequestId id, Json result) {
  return Response{.id = std::move(id), .outcome = std::move(result)};
}

Response ErrorResponse(std::optional<RequestId> id, RpcError error) {
  return Response{.id = std::move(id), .outcome = std::move(error)};
}

Json ToJson(const Message& message) {
  return std::visit([](const auto& alternative) { return EnvelopeOf(alternative); }, message);
}

std::string Serialize(const Message& message) {
  return DumpJson(ToJson(message));
}

}  // namespace dsb::mcp
