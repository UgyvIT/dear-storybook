#include "rpc_errors.h"

#include <format>
#include <utility>

#include "dsb/base/suggest.h"

namespace dsb::mcp {
namespace {

Json ContextData(std::string_view context) {
  if (context.empty()) {
    return nullptr;
  }
  return Json{{"context", context}};
}

}  // namespace

RpcError InvalidParams(std::string message, std::string_view context) {
  return RpcError{
      .code = kInvalidParams, .message = std::move(message), .data = ContextData(context)};
}

RpcError InternalError(std::string message) {
  return RpcError{.code = kInternalError, .message = std::move(message)};
}

RpcError ToRpcError(const Error& error) {
  const bool client_mistake =
      error.code == ErrorCode::kInvalidArgument || error.code == ErrorCode::kNotFound;
  return RpcError{.code = client_mistake ? kInvalidParams : kInternalError,
                  .message = error.message,
                  .data = ContextData(error.context)};
}

RpcError MethodNotFound(std::string_view method, std::span<const std::string_view> available) {
  std::string message = std::format("Unknown method '{}'", method);
  if (const auto suggestion = SuggestClosest(method, available)) {
    message += std::format("; did you mean '{}'?", *suggestion);
  }
  return RpcError{.code = kMethodNotFound, .message = std::move(message)};
}

}  // namespace dsb::mcp
