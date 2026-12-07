// Both protocol eras: the legacy initialize handshake and stateless requests that name their
// version in _meta, plus server/discover and the fields every result carries.

#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/mcp/json_rpc.h"
#include "dsb/mcp/protocol.h"
#include "dsb/mcp/server.h"

#include "support/mcp_client.h"

namespace dsb::mcp {
namespace {

using testing::Call;
using testing::CallError;
using testing::Exchange;
using testing::NotificationJson;
using testing::RequestJson;
using testing::Stateless;

Json InitializeParams(std::string_view version) {
  return {{"protocolVersion", version},
          {"capabilities", Json::object()},
          {"clientInfo", {{"name", "test-client"}, {"version", "0.1"}}}};
}

class ServerLifecycleTest : public ::testing::Test {
 protected:
  Server server_{testing::TestServerInfo()};
};

TEST_F(ServerLifecycleTest, NegotiatesEachLegacyVersion) {
  for (const std::string_view version : kLegacyVersions) {
    const Json result = Call(server_, "initialize", InitializeParams(version));
    EXPECT_EQ(result.at("protocolVersion"), version);
  }
}

TEST_F(ServerLifecycleTest, AnswersOtherVersionsWithTheNewestLegacyVersion) {
  for (const std::string_view version : {"2024-11-05", "2099-01-01", "", "2026-07-28"}) {
    const Json result = Call(server_, "initialize", InitializeParams(version));
    EXPECT_EQ(result.at("protocolVersion"), "2025-11-25") << version;
  }
}

TEST_F(ServerLifecycleTest, DescribesTheServerInTheInitializeResult) {
  const Json result = Call(server_, "initialize", InitializeParams("2025-06-18"));
  EXPECT_EQ(result.at("serverInfo"), testing::TestImplementation());
  EXPECT_EQ(result.at("instructions"), "Use the tools.");
  EXPECT_EQ(result.at("capabilities"), Json::object());
}

TEST_F(ServerLifecycleTest, LeavesOutAnEmptyTitleAndInstructions) {
  Server server({.name = "bare", .version = "0"});
  const Json result = Call(server, "initialize", InitializeParams("2025-11-25"));
  EXPECT_EQ(result.at("serverInfo"), (Json{{"name", "bare"}, {"version", "0"}}));
  EXPECT_FALSE(result.contains("instructions"));
  EXPECT_FALSE(Call(server, "server/discover").contains("instructions"));
}

TEST_F(ServerLifecycleTest, RefusesAnInitializeWithoutVersion) {
  const Json missing = CallError(server_, "initialize", {{"capabilities", Json::object()}});
  EXPECT_EQ(missing.at("code"), kInvalidParams);
  EXPECT_EQ(missing.at("message"), "Missing required 'protocolVersion'");
  EXPECT_EQ(missing.at("data"), (Json{{"context", "/params/protocolVersion"}}));
  const Json wrong_type = CallError(server_, "initialize", {{"protocolVersion", 20251125}});
  EXPECT_EQ(wrong_type.at("code"), kInvalidParams);
  EXPECT_EQ(CallError(server_, "initialize").at("code"), kInvalidParams);
}

TEST_F(ServerLifecycleTest, AcceptsTheInitializedNotificationSilently) {
  EXPECT_TRUE(Exchange(server_, NotificationJson("notifications/initialized")).is_null());
}

TEST_F(ServerLifecycleTest, ServesRequestsBeforeAndAfterRepeatedInitialization) {
  EXPECT_EQ(Call(server_, "ping").at("resultType"), "complete");
  EXPECT_EQ(Call(server_, "initialize", InitializeParams("2025-06-18")).at("protocolVersion"),
            "2025-06-18");
  EXPECT_EQ(Call(server_, "initialize", InitializeParams("2025-11-25")).at("protocolVersion"),
            "2025-11-25");
  EXPECT_EQ(Call(server_, "ping").at("resultType"), "complete");
}

TEST_F(ServerLifecycleTest, AnswersPingWithAnEmptyResult) {
  const Json result = Call(server_, "ping");
  EXPECT_EQ(result, (Json{{"resultType", "complete"},
                          {"_meta", {{kMetaServerInfo, testing::TestImplementation()}}}}));
}

TEST_F(ServerLifecycleTest, AcceptsEverySupportedVersionStatelessly) {
  for (const std::string_view version : kSupportedVersions) {
    const Json result = Call(server_, "ping", Stateless(version));
    EXPECT_EQ(result.at("resultType"), "complete") << version;
  }
}

TEST_F(ServerLifecycleTest, RefusesAnUnsupportedStatelessVersionWithTheSupportedList) {
  for (const std::string_view version : {"2099-01-01", "2024-11-05", ""}) {
    const Json reply = Exchange(server_, RequestJson("tools/list", Stateless(version), "call-7"));
    EXPECT_EQ(reply.at("id"), "call-7");
    const Json& error = reply.at("error");
    EXPECT_EQ(error.at("code"), kUnsupportedProtocolVersion);
    EXPECT_EQ(error.at("data"), (Json{{"supported", {"2026-07-28", "2025-11-25", "2025-06-18"}},
                                      {"requested", version}}));
    EXPECT_NE(error.at("message").get<std::string>().find("2026-07-28"), std::string::npos);
  }
}

TEST_F(ServerLifecycleTest, ChecksTheVersionBeforeTheMethod) {
  EXPECT_EQ(CallError(server_, "no/such/method", Stateless("1999-01-01")).at("code"),
            kUnsupportedProtocolVersion);
}

TEST_F(ServerLifecycleTest, RefusesAMalformedMeta) {
  const Json not_object = CallError(server_, "ping", {{"_meta", 5}});
  EXPECT_EQ(not_object.at("code"), kInvalidParams);
  EXPECT_EQ(not_object.at("data"), (Json{{"context", "/params/_meta"}}));
  const Json not_string = CallError(server_, "ping", {{"_meta", {{kMetaProtocolVersion, 7}}}});
  EXPECT_EQ(not_string.at("code"), kInvalidParams);
  EXPECT_EQ(not_string.at("data"),
            (Json{{"context", "/params/_meta/io.modelcontextprotocol~1protocolVersion"}}));
}

TEST_F(ServerLifecycleTest, TreatsMetaWithoutVersionAsLegacy) {
  EXPECT_EQ(Call(server_, "ping", {{"_meta", {{"progressToken", 3}}}}).at("resultType"),
            "complete");
  EXPECT_EQ(Call(server_, "ping", {{"_meta", nullptr}}).at("resultType"), "complete");
}

TEST_F(ServerLifecycleTest, DiscoversVersionsCapabilitiesAndInstructions) {
  const Json result = Call(server_, "server/discover", Stateless(kLatestProtocolVersion));
  EXPECT_EQ(result, (Json{{"supportedVersions", {"2026-07-28", "2025-11-25", "2025-06-18"}},
                          {"capabilities", Json::object()},
                          {"instructions", "Use the tools."},
                          {"resultType", "complete"},
                          {"ttlMs", 0},
                          {"cacheScope", "private"},
                          {"_meta", {{kMetaServerInfo, testing::TestImplementation()}}}}));
}

TEST_F(ServerLifecycleTest, AnswersDiscoverWithoutMetaToo) {
  EXPECT_EQ(Call(server_, "server/discover").at("supportedVersions").size(), 3U);
}

TEST_F(ServerLifecycleTest, MarksEveryResultCompleteAndIdentifiesTheServer) {
  for (const auto& [method, params] :
       {std::pair<std::string_view, Json>{"initialize", InitializeParams("2025-11-25")},
        {"ping", Json()},
        {"ping", Stateless("2026-07-28")},
        {"server/discover", Json()}}) {
    const Json result = Call(server_, method, params);
    EXPECT_EQ(result.at("resultType"), "complete") << method;
    EXPECT_EQ(result.at("_meta").at(kMetaServerInfo), testing::TestImplementation()) << method;
  }
}

TEST_F(ServerLifecycleTest, AddsCachingHintsOnlyToCacheableResults) {
  EXPECT_TRUE(Call(server_, "server/discover").contains("ttlMs"));
  EXPECT_FALSE(Call(server_, "ping").contains("ttlMs"));
  EXPECT_FALSE(Call(server_, "ping").contains("cacheScope"));
  EXPECT_FALSE(Call(server_, "initialize", InitializeParams("2025-11-25")).contains("ttlMs"));
}

}  // namespace
}  // namespace dsb::mcp
