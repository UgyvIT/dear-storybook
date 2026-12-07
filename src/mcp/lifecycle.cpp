#include "lifecycle.h"

#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/log.h"
#include "dsb/base/strings.h"
#include "dsb/mcp/protocol.h"

#include "rpc_errors.h"

namespace dsb::mcp {
namespace {

constexpr std::string_view kLogCategory = "mcp";

RpcError UnsupportedVersion(const std::string& requested) {
  return RpcError{
      .code = kUnsupportedProtocolVersion,
      .message = std::format("Unsupported protocol version '{}'; supported versions: {}", requested,
                             Join(kSupportedVersions, ", ")),
      .data = {{"supported", kSupportedVersions}, {"requested", requested}},
  };
}

// "name version" of the client from initialize's clientInfo, for the log.
std::string ClientName(const Json& params) {
  const auto info = params.find("clientInfo");
  if (info == params.end()) {
    return "An unnamed client";
  }
  const JsonObjectReader reader(*info);
  const std::string name = reader.String("name", "").value_or(std::string());
  const std::string version = reader.String("version", "").value_or(std::string());
  if (name.empty()) {
    return "An unnamed client";
  }
  return version.empty() ? name : std::format("{} {}", name, version);
}

// The version to answer a legacy initialize with: the requested one if it is a legacy version,
// otherwise the newest legacy version (the client then decides whether it can go on). The
// stateless version is not negotiable through initialize, which it does not have.
std::string_view NegotiateLegacyVersion(std::string_view requested) noexcept {
  return IsLegacyVersion(requested) ? requested : kLegacyVersions.front();
}

}  // namespace

Expected<std::optional<std::string>, RpcError> ReadStatelessVersion(const Json& params) {
  const auto meta = params.find("_meta");
  if (meta == params.end() || meta->is_null()) {
    return std::optional<std::string>{};
  }
  if (!meta->is_object()) {
    return Unexpected(
        InvalidParams(std::format("Expected an object for '_meta', got {}", JsonTypeName(*meta)),
                      "/params/_meta"));
  }
  const auto version = meta->find(kMetaProtocolVersion);
  if (version == meta->end()) {
    return std::optional<std::string>{};
  }
  if (!version->is_string()) {
    return Unexpected(InvalidParams(std::format("Expected a string for '{}', got {}",
                                                kMetaProtocolVersion, JsonTypeName(*version)),
                                    JsonPointerAppend("/params/_meta", kMetaProtocolVersion)));
  }
  std::string requested = version->get<std::string>();
  if (!IsSupportedVersion(requested)) {
    return Unexpected(UnsupportedVersion(requested));
  }
  return std::optional<std::string>(std::move(requested));
}

Json ImplementationJson(const ServerInfo& info) {
  Json implementation = Json::object();
  implementation["name"] = info.name;
  if (!info.title.empty()) {
    implementation["title"] = info.title;
  }
  implementation["version"] = info.version;
  return implementation;
}

MethodResult Initialize(const RequestContext& context, const ServerInfo& info,
                        const Json& capabilities) {
  const JsonObjectReader reader(context.params, "/params");
  const Expected<std::string> requested = reader.RequiredString("protocolVersion");
  if (!requested) {
    return Unexpected(ToRpcError(requested.error()));
  }
  const std::string_view version = NegotiateLegacyVersion(*requested);
  LogInfo(kLogCategory, "{} initialized protocol {} (asked for {})", ClientName(context.params),
          version, *requested);
  Json result = Json::object();
  result["protocolVersion"] = version;
  result["capabilities"] = capabilities;
  result["serverInfo"] = ImplementationJson(info);
  if (!info.instructions.empty()) {
    result["instructions"] = info.instructions;
  }
  return result;
}

Json Discover(const ServerInfo& info, const Json& capabilities) {
  Json result = Json::object();
  result["supportedVersions"] = kSupportedVersions;
  result["capabilities"] = capabilities;
  if (!info.instructions.empty()) {
    result["instructions"] = info.instructions;
  }
  return result;
}

void HandleNotification(const Notification& notification) {
  if (notification.method == "notifications/initialized") {
    LogDebug(kLogCategory, "The client confirmed initialization");
  } else if (notification.method == "notifications/cancelled") {
    LogDebug(kLogCategory, "Ignoring a cancellation; requests finish before the next is read");
  } else {
    LogDebug(kLogCategory, "Ignoring the notification '{}'", notification.method);
  }
}

}  // namespace dsb::mcp
