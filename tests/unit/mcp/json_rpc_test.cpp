#include "dsb/mcp/json_rpc.h"

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

namespace dsb::mcp {
namespace {

// The message parsed from `line`; the test fails if it is refused.
Message Parse(std::string_view line) {
  Expected<Message, MessageError> message = ParseMessage(line);
  if (!message) {
    ADD_FAILURE() << "refused " << line << ": " << message.error().error.message;
    return Notification{.method = ""};
  }
  return std::move(message).value();
}

// The request `message` holds; the test fails if it holds something else.
Request AsRequest(const Message& message) {
  if (const Request* request = std::get_if<Request>(&message)) {
    return *request;
  }
  ADD_FAILURE() << "not a request: " << Serialize(message);
  return Request{.id = RequestId(-1), .method = ""};
}

TEST(JsonRpcParse, ReadsARequestWithANumericId) {
  const Message message = Parse(R"({"jsonrpc":"2.0","id":7,"method":"tools/list","params":{}})");
  const Request& request = AsRequest(message);
  EXPECT_EQ(request.id, RequestId(7));
  EXPECT_FALSE(request.id.IsString());
  EXPECT_EQ(request.method, "tools/list");
  EXPECT_EQ(request.params, Json::object());
}

TEST(JsonRpcParse, ReadsARequestWithAStringId) {
  const Request& request = AsRequest(Parse(R"({"jsonrpc":"2.0","id":"abc-1","method":"ping"})"));
  EXPECT_EQ(request.id, RequestId("abc-1"));
  EXPECT_TRUE(request.id.IsString());
  EXPECT_TRUE(request.params.is_null());
}

TEST(JsonRpcParse, KeepsUnusualNumericIdsExactly) {
  const Message large = Parse(R"({"jsonrpc":"2.0","id":18446744073709551615,"method":"ping"})");
  EXPECT_EQ(AsRequest(large).id.ToString(), "18446744073709551615");
  const Message fractional = Parse(R"({"jsonrpc":"2.0","id":1.5,"method":"ping"})");
  EXPECT_EQ(AsRequest(fractional).id.ToString(), "1.5");
  const Message negative = Parse(R"({"jsonrpc":"2.0","id":-3,"method":"ping"})");
  EXPECT_EQ(AsRequest(negative).id, RequestId(-3));
}

TEST(JsonRpcParse, ReadsAMessageWithoutIdAsANotification) {
  const Message message =
      Parse(R"({"jsonrpc":"2.0","method":"notifications/initialized","params":{"a":1}})");
  ASSERT_TRUE(std::holds_alternative<Notification>(message));
  const auto& notification = std::get<Notification>(message);
  EXPECT_EQ(notification.method, "notifications/initialized");
  EXPECT_EQ(notification.params, (Json{{"a", 1}}));
}

TEST(JsonRpcParse, TreatsNullParamsAsAbsentAndAcceptsArrays) {
  EXPECT_TRUE(
      AsRequest(Parse(R"({"jsonrpc":"2.0","id":1,"method":"m","params":null})")).params.is_null());
  EXPECT_EQ(AsRequest(Parse(R"({"jsonrpc":"2.0","id":1,"method":"m","params":[1,2]})")).params,
            (Json{1, 2}));
}

TEST(JsonRpcParse, IgnoresMembersTheEnvelopeDoesNotDefine) {
  const Request& request =
      AsRequest(Parse(R"({"extra":true,"jsonrpc":"2.0","id":2,"method":"m","more":[1]})"));
  EXPECT_EQ(request.method, "m");
}

TEST(JsonRpcParse, ToleratesSurroundingWhitespace) {
  EXPECT_EQ(AsRequest(Parse(" \t{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"m\"}\r ")).method, "m");
}

TEST(JsonRpcParse, ReadsASuccessResponse) {
  const Message message = Parse(R"({"jsonrpc":"2.0","id":"x","result":{"ok":true}})");
  ASSERT_TRUE(std::holds_alternative<Response>(message));
  const auto& response = std::get<Response>(message);
  EXPECT_FALSE(response.IsError());
  EXPECT_EQ(response.id, RequestId("x"));
  EXPECT_EQ(std::get<Json>(response.outcome), (Json{{"ok", true}}));
}

TEST(JsonRpcParse, ReadsErrorResponsesWithOrWithoutId) {
  const Message with_id =
      Parse(R"({"jsonrpc":"2.0","id":4,"error":{"code":-32601,"message":"No","data":[1]}})");
  ASSERT_TRUE(std::holds_alternative<Response>(with_id));
  const auto& response = std::get<Response>(with_id);
  ASSERT_TRUE(response.IsError());
  const auto& error = std::get<RpcError>(response.outcome);
  EXPECT_EQ(error.code, kMethodNotFound);
  EXPECT_EQ(error.message, "No");
  EXPECT_EQ(error.data, (Json{1}));
  EXPECT_EQ(response.id, RequestId(4));

  for (const std::string_view line :
       {R"({"jsonrpc":"2.0","error":{"code":-32700,"message":"Bad"}})",
        R"({"jsonrpc":"2.0","id":null,"error":{"code":-32700,"message":"Bad"}})"}) {
    const Message message = Parse(line);
    ASSERT_TRUE(std::holds_alternative<Response>(message)) << line;
    EXPECT_FALSE(std::get<Response>(message).id.has_value()) << line;
  }
}

TEST(RequestId, ComparesByTypeAndValue) {
  EXPECT_EQ(RequestId(1), RequestId(1));
  EXPECT_NE(RequestId("1"), RequestId(1));
  EXPECT_EQ(RequestId("1").ToString(), "\"1\"");
  EXPECT_EQ(RequestId(1).ToString(), "1");
}

TEST(RequestId, AcceptsOnlyStringsAndNumbers) {
  EXPECT_TRUE(RequestId::FromJson(Json("a")).has_value());
  EXPECT_TRUE(RequestId::FromJson(Json(0.25)).has_value());
  EXPECT_FALSE(RequestId::FromJson(Json()).has_value());
  EXPECT_FALSE(RequestId::FromJson(Json(true)).has_value());
  EXPECT_FALSE(RequestId::FromJson(Json::object()).has_value());
  EXPECT_FALSE(RequestId::FromJson(Json::array()).has_value());
}

TEST(JsonRpcSerialize, WritesARequestWithTheVersionFirst) {
  const Request request{.id = RequestId(7), .method = "tools/list", .params = Json::object()};
  EXPECT_EQ(Serialize(request), R"({"jsonrpc":"2.0","id":7,"method":"tools/list","params":{}})");
}

TEST(JsonRpcSerialize, LeavesOutAbsentParams) {
  EXPECT_EQ(Serialize(Request{.id = RequestId("a"), .method = "ping"}),
            R"({"jsonrpc":"2.0","id":"a","method":"ping"})");
  EXPECT_EQ(Serialize(Notification{.method = "notifications/initialized"}),
            R"({"jsonrpc":"2.0","method":"notifications/initialized"})");
}

TEST(JsonRpcSerialize, WritesASuccessResponse) {
  EXPECT_EQ(Serialize(SuccessResponse(RequestId(3), Json::object())),
            R"({"jsonrpc":"2.0","id":3,"result":{}})");
}

TEST(JsonRpcSerialize, WritesErrorsWithDataOnlyWhenPresent) {
  EXPECT_EQ(Serialize(ErrorResponse(RequestId(3), {.code = kInvalidParams, .message = "Bad"})),
            R"({"jsonrpc":"2.0","id":3,"error":{"code":-32602,"message":"Bad"}})");
  const RpcError with_data{.code = -32022, .message = "Old", .data = {{"requested", "1"}}};
  EXPECT_EQ(Serialize(ErrorResponse(RequestId("q"), with_data)),
            R"({"jsonrpc":"2.0","id":"q","error":{"code":-32022,"message":"Old",)"
            R"("data":{"requested":"1"}}})");
}

TEST(JsonRpcSerialize, LeavesOutTheIdOfAnErrorAboutAnUnreadableMessage) {
  EXPECT_EQ(Serialize(ErrorResponse(std::nullopt, {.code = kParseError, .message = "Bad"})),
            R"({"jsonrpc":"2.0","error":{"code":-32700,"message":"Bad"}})");
}

TEST(JsonRpcSerialize, StaysOnOneLine) {
  const std::string line =
      Serialize(SuccessResponse(RequestId(1), {{"text", "two\nlines\r\n"}, {"list", {1, 2}}}));
  EXPECT_EQ(line.find('\n'), std::string::npos);
  EXPECT_EQ(line.find('\r'), std::string::npos);
  EXPECT_EQ(line, R"({"jsonrpc":"2.0","id":1,"result":{"text":"two\nlines\r\n","list":[1,2]}})");
}

TEST(JsonRpcSerialize, ReplacesMalformedUtf8) {
  const std::string line = Serialize(SuccessResponse(RequestId(1), {{"text", "a\xff"}}));
  EXPECT_EQ(line, "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{\"text\":\"a\xef\xbf\xbd\"}}");
}

TEST(JsonRpcSerialize, RoundTripsEveryKindOfMessage) {
  const std::vector<Message> messages = {
      Request{.id = RequestId("r"), .method = "tools/call", .params = {{"name", "x"}}},
      Notification{.method = "notifications/cancelled", .params = {{"requestId", 1}}},
      SuccessResponse(RequestId(9), {{"tools", Json::array()}}),
      ErrorResponse(RequestId(2), {.code = kInternalError, .message = "Boom", .data = {1}}),
  };
  for (const Message& message : messages) {
    const std::string line = Serialize(message);
    const Message parsed = Parse(line);
    EXPECT_EQ(Serialize(parsed), line);
    EXPECT_EQ(parsed.index(), message.index()) << line;
  }
}

}  // namespace
}  // namespace dsb::mcp
