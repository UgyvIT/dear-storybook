#pragma once

// Protocol eras and the lifecycle methods. The legacy era negotiates its version once through
// initialize; the stateless era (2026-07-28) names the version in every request's _meta and
// discovers the server through server/discover. The server keeps no session either way.

#include <optional>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/mcp/json_rpc.h"
#include "dsb/mcp/server.h"

#include "method_table.h"

namespace dsb::mcp {

/// The version to answer a legacy initialize with: the requested one if it is a legacy
/// version, otherwise the newest legacy version (the client then decides whether it can go
/// on). The stateless version is not negotiable through initialize, which it does not have.
[[nodiscard]] std::string_view NegotiateLegacyVersion(std::string_view requested) noexcept;

/// The version a request names in params._meta (stateless era), or nullopt for a legacy
/// request. An unsupported version fails with kUnsupportedProtocolVersion and
/// data {supported, requested}; a malformed _meta fails with kInvalidParams.
[[nodiscard]] Expected<std::optional<std::string>, RpcError> ReadStatelessVersion(
    const Json& params);

/// The MCP Implementation object describing the server: name, title (when set) and version.
[[nodiscard]] Json ImplementationJson(const ServerInfo& info);

/// The initialize result: the negotiated version, `capabilities`, the server's description
/// and its instructions (when set). Fails with kInvalidParams without a protocolVersion.
[[nodiscard]] MethodResult Initialize(const RequestContext& context, const ServerInfo& info,
                                      const Json& capabilities);

/// The server/discover result: supported versions, `capabilities` and instructions.
[[nodiscard]] Json Discover(const ServerInfo& info, const Json& capabilities);

/// Handles a notification. Nothing is ever answered: initialized and cancelled are logged
/// (requests run synchronously, so a cancellation always arrives after the reply), and
/// unknown notifications are ignored, as JSON-RPC requires.
void HandleNotification(const Notification& notification);

}  // namespace dsb::mcp
