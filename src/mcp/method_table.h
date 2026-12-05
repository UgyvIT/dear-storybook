#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/mcp/json_rpc.h"

namespace dsb::mcp {

/// What a method handler sees of a request.
struct RequestContext {
  /// The request's params: always an object (empty when the request had none).
  Json params = Json::object();
  /// The version a stateless request named in _meta; nullopt for a legacy request.
  std::optional<std::string> protocol_version{};

  [[nodiscard]] bool IsStateless() const noexcept { return protocol_version.has_value(); }
};

/// Whether a result is a 2026-07-28 CacheableResult (list, read and discover results), which
/// must carry ttlMs and cacheScope.
enum class ResultKind { kPlain, kCacheable };

/// A handler's outcome: the result object, or the error to answer with.
using MethodResult = Expected<Json, RpcError>;
/// Serves one method. May throw; the dispatcher turns exceptions into kInternalError.
using MethodHandler = std::function<MethodResult(const RequestContext&)>;

/// One method the server implements.
struct Method {
  ResultKind kind = ResultKind::kPlain;
  MethodHandler handler;
  /// Whether the method is currently offered (its capability is advertised); empty means
  /// always. An unavailable method is answered like an unknown one, as MCP requires.
  std::function<bool()> available{};

  [[nodiscard]] bool IsAvailable() const { return !available || available(); }
};

/// The methods of a server by name.
class MethodTable {
 public:
  /// Adds or replaces the method called `name`.
  void Add(std::string name, Method method);

  /// The method called `name` if it exists and is available, otherwise null.
  [[nodiscard]] const Method* Find(std::string_view name) const;

  /// The names of the available methods, sorted; used for "did you mean" hints.
  [[nodiscard]] std::vector<std::string_view> AvailableNames() const;

 private:
  std::map<std::string, Method, std::less<>> methods_;
};

}  // namespace dsb::mcp
