#pragma once

// MCP protocol versions and reserved names, in one place. The server speaks two eras:
// - stateless (2026-07-28): no handshake; every request names its version in
//   params._meta["io.modelcontextprotocol/protocolVersion"];
// - legacy (2025-11-25, 2025-06-18): an initialize request negotiates the version once.

#include <algorithm>
#include <array>
#include <string_view>

namespace dsb::mcp {

/// The newest version this server implements; the stateless era.
inline constexpr std::string_view kLatestProtocolVersion = "2026-07-28";

/// Every version the server accepts, newest first.
inline constexpr std::array<std::string_view, 3> kSupportedVersions = {"2026-07-28", "2025-11-25",
                                                                       "2025-06-18"};

/// The versions negotiated through initialize, newest first.
inline constexpr std::array<std::string_view, 2> kLegacyVersions = {"2025-11-25", "2025-06-18"};

/// Request _meta key: the protocol version of a stateless request.
inline constexpr std::string_view kMetaProtocolVersion = "io.modelcontextprotocol/protocolVersion";
/// Request _meta key: the client's capabilities for one stateless request.
inline constexpr std::string_view kMetaClientCapabilities =
    "io.modelcontextprotocol/clientCapabilities";
/// Request _meta key: the client's self-description.
inline constexpr std::string_view kMetaClientInfo = "io.modelcontextprotocol/clientInfo";
/// Result _meta key: the server's self-description, added to every result.
inline constexpr std::string_view kMetaServerInfo = "io.modelcontextprotocol/serverInfo";

/// Error code for a request whose protocol version the server does not support.
inline constexpr int kUnsupportedProtocolVersion = -32022;
/// Error code for an unknown resource in the legacy era; the stateless era uses
/// kInvalidParams (-32602) instead.
inline constexpr int kLegacyResourceNotFound = -32002;

/// True for every version in kSupportedVersions.
[[nodiscard]] constexpr bool IsSupportedVersion(std::string_view version) noexcept {
  return std::ranges::find(kSupportedVersions, version) != kSupportedVersions.end();
}

/// True for the versions negotiated through initialize.
[[nodiscard]] constexpr bool IsLegacyVersion(std::string_view version) noexcept {
  return std::ranges::find(kLegacyVersions, version) != kLegacyVersions.end();
}

}  // namespace dsb::mcp
