#include "params.h"

#include <format>
#include <utility>

#include "dsb/base/suggest.h"

#include "rpc_errors.h"

namespace dsb::mcp {

Expected<void, RpcError> RejectCursor(const RequestContext& context) {
  const auto cursor = context.params.find("cursor");
  if (cursor == context.params.end() || cursor->is_null()) {
    return {};
  }
  if (!cursor->is_string()) {
    return Unexpected(
        InvalidParams(std::format("Expected a string for 'cursor', got {}", JsonTypeName(*cursor)),
                      "/params/cursor"));
  }
  return Unexpected(InvalidParams(
      "Unknown cursor; this server returns complete lists and never hands out cursors",
      "/params/cursor"));
}

Expected<std::string, RpcError> RequiredString(const RequestContext& context,
                                               std::string_view key) {
  const JsonObjectReader reader(context.params, "/params");
  Expected<std::string> value = reader.RequiredString(key);
  if (!value) {
    return Unexpected(ToRpcError(value.error()));
  }
  return std::move(value).value();
}

Expected<Json, RpcError> OptionalObject(const RequestContext& context, std::string_view key) {
  const auto member = context.params.find(key);
  if (member == context.params.end() || member->is_null()) {
    return Json::object();
  }
  if (!member->is_object()) {
    return Unexpected(InvalidParams(
        std::format("Expected an object for '{}', got {}", key, JsonTypeName(*member)),
        JsonPointerAppend("/params", key)));
  }
  return *member;
}

RpcError UnknownName(std::string_view what, std::string_view name,
                     std::span<const std::string_view> known, std::string_view context) {
  std::string message = std::format("Unknown {} '{}'", what, name);
  if (const auto suggestion = SuggestClosest(name, known)) {
    message += std::format("; did you mean '{}'?", *suggestion);
  }
  return InvalidParams(std::move(message), context);
}

}  // namespace dsb::mcp
