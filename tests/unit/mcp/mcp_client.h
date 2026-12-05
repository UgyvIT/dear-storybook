#pragma once

// A minimal in-test MCP client: builds envelopes, sends them through Server::HandleLine and
// reads the replies back as JSON.

#include <string_view>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/mcp/server.h"

namespace dsb::mcp::testing {

/// The identity every test server reports.
[[nodiscard]] ServerInfo TestServerInfo();

/// The serverInfo object TestServerInfo() produces on the wire.
[[nodiscard]] Json TestImplementation();

/// A request envelope; `params` is left out when null.
[[nodiscard]] Json RequestJson(std::string_view method, Json params = nullptr, Json id = 1);

/// A notification envelope; `params` is left out when null.
[[nodiscard]] Json NotificationJson(std::string_view method, Json params = nullptr);

/// `params` with the _meta of a stateless request for `version`.
[[nodiscard]] Json Stateless(std::string_view version, Json params = Json::object());

/// Sends `message` as one line; the parsed reply, or null when the server stays silent.
[[nodiscard]] Json Exchange(Server& server, const Json& message);

/// Sends a raw line; the parsed reply, or null when the server stays silent.
[[nodiscard]] Json ExchangeLine(Server& server, std::string_view line);

/// Calls `method` and returns the result; the test fails on an error reply.
[[nodiscard]] Json Call(Server& server, std::string_view method, Json params = nullptr);

/// Calls `method` and returns the error object; the test fails on a successful reply.
[[nodiscard]] Json CallError(Server& server, std::string_view method, Json params = nullptr);

/// The error object of `reply`; the test fails unless it is an error reply.
[[nodiscard]] Json ErrorOf(const Json& reply);

}  // namespace dsb::mcp::testing
