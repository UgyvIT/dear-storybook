// How the server answers lines that are not ordinary requests, and its transport loop.

#include <ios>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/mcp/json_rpc.h"
#include "dsb/mcp/server.h"
#include "dsb/mcp/transport.h"

#include "support/expected_access.h"
#include "support/mcp_client.h"

namespace dsb::mcp {
namespace {

using dsb::testing::ValueOf;
using testing::CallError;
using testing::ErrorOf;
using testing::Exchange;
using testing::ExchangeLine;
using testing::NotificationJson;
using testing::RequestJson;

class ServerMessagesTest : public ::testing::Test {
 protected:
  Server server_{testing::TestServerInfo()};
};

TEST_F(ServerMessagesTest, AnswersMalformedJsonWithAParseErrorWithoutId) {
  const Json reply = ExchangeLine(server_, R"({"jsonrpc":"2.0","id":1,"method":)");
  EXPECT_EQ(ErrorOf(reply).at("code"), kParseError);
  EXPECT_FALSE(reply.contains("id"));
  EXPECT_EQ(reply.at("jsonrpc"), "2.0");
}

// Neither may throw out of the server or overflow its stack.
TEST_F(ServerMessagesTest, AnswersHugeNumbersAndDeepNestingWithAParseError) {
  const std::string huge = R"({"jsonrpc":"2.0","id":1,"method":"ping","params":{"x":1e400}})";
  EXPECT_EQ(ErrorOf(ExchangeLine(server_, huge)).at("code"), kParseError);
  const std::string deep = R"({"jsonrpc":"2.0","method":"ping","id":)" + std::string(100000, '[')
                           + std::string(100000, ']') + "}";
  EXPECT_EQ(ErrorOf(ExchangeLine(server_, deep)).at("code"), kParseError);
}

TEST_F(ServerMessagesTest, AnswersMalformedUtf8WithAParseError) {
  const Json reply = ExchangeLine(server_, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"\xff\"}");
  EXPECT_EQ(ErrorOf(reply).at("code"), kParseError);
}

TEST_F(ServerMessagesTest, RefusesBatches) {
  const Json batch = Json::array({RequestJson("ping"), RequestJson("ping", nullptr, 2)});
  const Json reply = Exchange(server_, batch);
  EXPECT_EQ(ErrorOf(reply).at("code"), kInvalidRequest);
  EXPECT_FALSE(reply.contains("id"));
}

TEST_F(ServerMessagesTest, RefusesOtherJsonRpcVersionsAndEchoesTheId) {
  Json request = RequestJson("ping", nullptr, "req-1");
  request["jsonrpc"] = "1.0";
  const Json reply = Exchange(server_, request);
  EXPECT_EQ(ErrorOf(reply).at("code"), kInvalidRequest);
  EXPECT_EQ(reply.at("id"), "req-1");
}

TEST_F(ServerMessagesTest, RefusesAMessageWithoutMethod) {
  const Json reply = Exchange(server_, {{"jsonrpc", "2.0"}, {"id", 4}});
  EXPECT_EQ(ErrorOf(reply).at("code"), kInvalidRequest);
  EXPECT_EQ(reply.at("id"), 4);
}

TEST_F(ServerMessagesTest, AnswersUnknownMethodsWithASuggestion) {
  const Json error = CallError(server_, "pnig");
  EXPECT_EQ(error.at("code"), kMethodNotFound);
  EXPECT_EQ(error.at("message"), "Unknown method 'pnig'; did you mean 'ping'?");
  EXPECT_EQ(CallError(server_, "completely/unrelated").at("message"),
            "Unknown method 'completely/unrelated'");
}

TEST_F(ServerMessagesTest, RefusesParamsThatAreNotAnObject) {
  const Json error = CallError(server_, "ping", Json::array({1}));
  EXPECT_EQ(error.at("code"), kInvalidParams);
  EXPECT_EQ(error.at("message"), "Expected an object for 'params', got array");
  EXPECT_EQ(error.at("data"), (Json{{"context", "/params"}}));
}

TEST_F(ServerMessagesTest, EchoesStringAndNumericIds) {
  for (const Json& id : {Json("abc"), Json(0), Json(-12), Json(9007199254740993U), Json(2.5)}) {
    const Json reply = Exchange(server_, RequestJson("ping", nullptr, id));
    EXPECT_EQ(reply.at("id"), id);
    EXPECT_TRUE(reply.contains("result"));
  }
}

TEST_F(ServerMessagesTest, StaysSilentForNotificationsResponsesAndBlankLines) {
  EXPECT_TRUE(Exchange(server_, NotificationJson("notifications/cancelled",
                                                 {{"requestId", 1}, {"reason", "user"}}))
                  .is_null());
  EXPECT_TRUE(Exchange(server_, NotificationJson("notifications/unknown", {1, 2})).is_null());
  EXPECT_TRUE(Exchange(server_, NotificationJson("ping")).is_null());
  EXPECT_TRUE(
      Exchange(server_, {{"jsonrpc", "2.0"}, {"id", 3}, {"result", Json::object()}}).is_null());
  EXPECT_TRUE(ExchangeLine(server_, "").is_null());
  EXPECT_TRUE(ExchangeLine(server_, " \t\r").is_null());
}

TEST_F(ServerMessagesTest, KeepsWorkingAfterMoving) {
  Server moved = std::move(server_);
  EXPECT_EQ(testing::Call(moved, "ping").at("resultType"), "complete");
}

TEST(ServerRun, AnswersEveryLineInOrderUntilTheInputEnds) {
  Server server(testing::TestServerInfo());
  MemoryTransport transport;
  transport.PushLine(DumpJson(RequestJson("ping", nullptr, 1)));
  transport.PushLine(DumpJson(NotificationJson("notifications/initialized")));
  transport.PushInput("\r\n\n");
  transport.PushLine("not json");
  transport.PushInput(DumpJson(RequestJson("ping", nullptr, "last")));  // no terminator
  ASSERT_TRUE(server.Run(transport));
  const std::vector<std::string> output = transport.TakeOutput();
  ASSERT_EQ(output.size(), 3U);
  EXPECT_EQ(ValueOf(ParseJson(output[0])).at("id"), 1);
  EXPECT_EQ(ValueOf(ParseJson(output[1])).at("error").at("code"), kParseError);
  EXPECT_EQ(ValueOf(ParseJson(output[2])).at("id"), "last");
}

TEST(ServerRun, AnswersAnOversizedLineAndGoesOn) {
  Server server(testing::TestServerInfo());
  MemoryTransport transport(64);
  transport.PushLine(std::string(100, ' ') + DumpJson(RequestJson("ping")));
  transport.PushLine(DumpJson(RequestJson("ping", nullptr, 2)));
  ASSERT_TRUE(server.Run(transport));
  const std::vector<std::string> output = transport.TakeOutput();
  ASSERT_EQ(output.size(), 2U);
  const Json oversized = ValueOf(ParseJson(output[0]));
  EXPECT_EQ(oversized.at("error").at("code"), kInvalidRequest);
  EXPECT_EQ(oversized.at("error").at("message"),
            "Message exceeds the limit of 64 bytes and was discarded");
  EXPECT_FALSE(oversized.contains("id"));
  EXPECT_EQ(ValueOf(ParseJson(output[1])).at("id"), 2);
}

TEST(ServerRun, ServesStandardStreams) {
  Server server(testing::TestServerInfo());
  std::istringstream in(DumpJson(RequestJson("ping")) + "\r\n");
  std::ostringstream out;
  StdioTransport transport(in, out);
  ASSERT_TRUE(server.Run(transport));
  const std::string written = out.str();
  ASSERT_FALSE(written.empty());
  EXPECT_EQ(written.find('\n'), written.size() - 1);
  EXPECT_EQ(ValueOf(ParseJson(written)).at("id"), 1);
}

TEST(ServerRun, StopsWhenAReplyCannotBeWritten) {
  Server server(testing::TestServerInfo());
  std::istringstream in(DumpJson(RequestJson("ping")) + "\n" + DumpJson(RequestJson("ping")));
  std::ostringstream out;
  out.setstate(std::ios::badbit);
  StdioTransport transport(in, out);
  const Expected<void> served = server.Run(transport);
  ASSERT_FALSE(served);
  EXPECT_EQ(served.error().code, ErrorCode::kIo);
}

}  // namespace
}  // namespace dsb::mcp
