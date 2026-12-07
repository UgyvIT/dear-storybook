#include "rpc_errors.h"

#include <cstddef>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/log.h"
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
  message += DidYouMean(method, available);
  return RpcError{.code = kMethodNotFound, .message = std::move(message)};
}

std::string OversizedLineReply(std::size_t limit) {
  LogWarn("mcp", "Discarded an incoming line over {} bytes", limit);
  return Serialize(ErrorResponse(
      std::nullopt,
      {.code = kInvalidRequest,
       .message = std::format("Message exceeds the limit of {} bytes and was discarded", limit)}));
}

}  // namespace dsb::mcp
