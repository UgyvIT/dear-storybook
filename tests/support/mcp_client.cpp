#include "support/mcp_client.h"

#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "dsb/mcp/protocol.h"

namespace dsb::mcp::testing {

ServerInfo TestServerInfo() {
  return {.name = "test-server",
          .title = "Test Server",
          .version = "1.2.3",
          .instructions = "Use the tools."};
}

Json TestImplementation() {
  return {{"name", "test-server"}, {"title", "Test Server"}, {"version", "1.2.3"}};
}

Json RequestJson(std::string_view method, Json params, Json id) {
  Json request = {{"jsonrpc", "2.0"}, {"id", std::move(id)}, {"method", method}};
  if (!params.is_null()) {
    request["params"] = std::move(params);
  }
  return request;
}

Json NotificationJson(std::string_view method, Json params) {
  Json notification = {{"jsonrpc", "2.0"}, {"method", method}};
  if (!params.is_null()) {
    notification["params"] = std::move(params);
  }
  return notification;
}

Json Stateless(std::string_view version, Json params) {
  params["_meta"][std::string(kMetaProtocolVersion)] = version;
  params["_meta"][std::string(kMetaClientCapabilities)] = Json::object();
  return params;
}

Json ExchangeLine(Server& server, std::string_view line) {
  const std::optional<std::string> reply = server.HandleLine(line);
  if (!reply) {
    return nullptr;
  }
  EXPECT_EQ(reply->find('\n'), std::string::npos) << *reply;
  Expected<Json> parsed = ParseJson(*reply);
  if (!parsed) {
    ADD_FAILURE() << "unparsable reply " << *reply;
    return nullptr;
  }
  return std::move(parsed).value();
}

Json Exchange(Server& server, const Json& message) {
  return ExchangeLine(server, DumpJson(message));
}

Json Call(Server& server, std::string_view method, Json params) {
  const Json reply = Exchange(server, RequestJson(method, std::move(params)));
  if (!reply.contains("result")) {
    ADD_FAILURE() << method << " failed: " << DumpJson(reply);
    return Json::object();
  }
  EXPECT_EQ(reply.value("id", Json()), 1);
  return reply.at("result");
}

Json CallError(Server& server, std::string_view method, Json params) {
  return ErrorOf(Exchange(server, RequestJson(method, std::move(params))));
}

Json ErrorOf(const Json& reply) {
  if (!reply.is_object() || !reply.contains("error")) {
    ADD_FAILURE() << "expected an error reply, got " << DumpJson(reply);
    return Json::object();
  }
  return reply.at("error");
}

}  // namespace dsb::mcp::testing
