#include "dispatcher.h"

#include <exception>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/log.h"
#include "dsb/mcp/protocol.h"

#include "lifecycle.h"
#include "rpc_errors.h"

namespace dsb::mcp {
namespace {

constexpr std::string_view kLogCategory = "mcp";

Expected<RequestContext, RpcError> MakeContext(Json params) {
  if (params.is_null()) {
    params = Json::object();
  }
  if (!params.is_object()) {
    return Unexpected(InvalidParams(
        std::format("Expected an object for 'params', got {}", JsonTypeName(params)), "/params"));
  }
  Expected<std::optional<std::string>, RpcError> version = ReadStatelessVersion(params);
  if (!version) {
    return Unexpected(std::move(version).error());
  }
  return RequestContext{.params = std::move(params),
                        .protocol_version = std::move(version).value()};
}

MethodResult Invoke(const Method& method, std::string_view name, const RequestContext& context) {
  try {
    MethodResult result = method.handler(context);
    if (result && !result->is_object()) {
      return Unexpected(
          InternalError(std::format("'{}' produced a result that is not an object", name)));
    }
    return result;
  } catch (const std::exception& exception) {
    LogError(kLogCategory, "'{}' failed: {}", name, exception.what());
    return Unexpected(InternalError(
        std::format("Internal error while handling '{}': {}", name, exception.what())));
  } catch (...) {
    LogError(kLogCategory, "'{}' failed with an unknown exception", name);
    return Unexpected(InternalError(std::format("Internal error while handling '{}'", name)));
  }
}

// Adds `key` unless the handler already chose a value.
void AddDefault(Json& result, const char* key, Json value) {
  if (!result.contains(key)) {
    result[key] = std::move(value);
  }
}

Json Decorate(Json result, ResultKind kind, const Json& server_info) {
  AddDefault(result, "resultType", "complete");
  if (kind == ResultKind::kCacheable) {
    AddDefault(result, "ttlMs", 0);
    AddDefault(result, "cacheScope", "private");
  }
  Json& meta = result["_meta"];
  if (!meta.is_object()) {
    meta = Json::object();
  }
  meta[std::string(kMetaServerInfo)] = server_info;
  return result;
}

}  // namespace

Response Dispatch(const MethodTable& methods, Request request, const Json& server_info) {
  Expected<RequestContext, RpcError> context = MakeContext(std::move(request.params));
  if (!context) {
    return ErrorResponse(std::move(request.id), std::move(context).error());
  }
  const Method* method = methods.Find(request.method);
  if (method == nullptr) {
    return ErrorResponse(std::move(request.id),
                         MethodNotFound(request.method, methods.AvailableNames()));
  }
  MethodResult result = Invoke(*method, request.method, *context);
  if (!result) {
    return ErrorResponse(std::move(request.id), std::move(result).error());
  }
  return SuccessResponse(std::move(request.id),
                         Decorate(std::move(result).value(), method->kind, server_info));
}

}  // namespace dsb::mcp
