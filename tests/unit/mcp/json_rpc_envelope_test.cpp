// Refusals of malformed JSON-RPC envelopes: the error code, the recovered id and a message that
// names the problem.

#include <string>
#include <string_view>
#include <variant>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/mcp/json_rpc.h"

namespace dsb::mcp {
namespace {

// The refusal of `line`; the test fails if the line parses.
MessageError Refusal(std::string_view line) {
  const Expected<Message, MessageError> message = ParseMessage(line);
  if (message) {
    ADD_FAILURE() << "accepted " << line;
    return {};
  }
  return message.error();
}

bool Mentions(const MessageError& refusal, std::string_view text) {
  return refusal.error.message.find(text) != std::string::npos;
}

TEST(JsonRpcEnvelope, RefusesMalformedJsonAsAParseError) {
  for (const std::string_view line : {"{", R"({"jsonrpc":"2.0",})", "nope", "{} {}", ""}) {
    const MessageError refusal = Refusal(line);
    EXPECT_EQ(refusal.error.code, kParseError) << line;
    EXPECT_FALSE(refusal.id.has_value()) << line;
    EXPECT_TRUE(Mentions(refusal, "Parse error at byte")) << refusal.error.message;
  }
}

// A number too big for a double, and nesting too deep, have no byte to point at.
TEST(JsonRpcEnvelope, RefusesJsonItCannotHoldAsAParseError) {
  const std::string deep =
      std::string(kMaxJsonDepth + 1, '[') + std::string(kMaxJsonDepth + 1, ']');
  for (const std::string& line :
       {std::string(R"({"jsonrpc":"2.0","id":1e400,"method":"ping"})"), deep}) {
    const MessageError refusal = Refusal(line);
    EXPECT_EQ(refusal.error.code, kParseError) << line;
    EXPECT_EQ(refusal.error.message.rfind("Parse error: ", 0), 0U) << refusal.error.message;
  }
}

TEST(JsonRpcEnvelope, RefusesMalformedUtf8AsAParseError) {
  const MessageError refusal = Refusal("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"m\xc3\x28\"}");
  EXPECT_EQ(refusal.error.code, kParseError);
  EXPECT_TRUE(Mentions(refusal, "not valid UTF-8")) << refusal.error.message;
}

TEST(JsonRpcEnvelope, RefusesBatches) {
  for (const std::string_view line : {"[]", R"([{"jsonrpc":"2.0","id":1,"method":"ping"}])"}) {
    const MessageError refusal = Refusal(line);
    EXPECT_EQ(refusal.error.code, kInvalidRequest) << line;
    EXPECT_TRUE(Mentions(refusal, "Batches are not supported")) << refusal.error.message;
  }
}

TEST(JsonRpcEnvelope, RefusesValuesThatAreNotObjects) {
  for (const std::string_view line : {"5", "\"text\"", "null", "true"}) {
    const MessageError refusal = Refusal(line);
    EXPECT_EQ(refusal.error.code, kInvalidRequest) << line;
    EXPECT_TRUE(Mentions(refusal, "Expected a JSON-RPC message object")) << line;
  }
}

TEST(JsonRpcEnvelope, RefusesAMissingVersionButKeepsTheId) {
  const MessageError refusal = Refusal(R"({"id":5,"method":"ping"})");
  EXPECT_EQ(refusal.error.code, kInvalidRequest);
  EXPECT_EQ(refusal.id, RequestId(5));
  EXPECT_TRUE(Mentions(refusal, R"(Missing "jsonrpc": "2.0")")) << refusal.error.message;
}

// The id of a response numbers a request of the server's: refused under it, the refusal would
// answer the client's own request with that number.
TEST(JsonRpcEnvelope, RefusesAResponseWithoutAVersionWithoutItsId) {
  for (const std::string_view line :
       {R"({"id":7,"result":{}})",
        R"({"jsonrpc":"1.0","id":7,"error":{"code":1,"message":"x"}})"}) {
    const MessageError refusal = Refusal(line);
    EXPECT_EQ(refusal.error.code, kInvalidRequest) << line;
    EXPECT_FALSE(refusal.id.has_value()) << line;
  }
}

TEST(JsonRpcEnvelope, RefusesOtherVersions) {
  for (const std::string_view line : {R"({"jsonrpc":"1.0","id":"a","method":"ping"})",
                                      R"({"jsonrpc":2.0,"id":"a","method":"ping"})",
                                      R"({"jsonrpc":"2.0 ","id":"a","method":"ping"})",
                                      R"({"jsonrpc":null,"id":"a","method":"ping"})"}) {
    const MessageError refusal = Refusal(line);
    EXPECT_EQ(refusal.error.code, kInvalidRequest) << line;
    EXPECT_EQ(refusal.id, RequestId("a")) << line;
    EXPECT_TRUE(Mentions(refusal, "Unsupported JSON-RPC version")) << refusal.error.message;
  }
}

TEST(JsonRpcEnvelope, RefusesAMethodThatIsNotAString) {
  const MessageError refusal = Refusal(R"({"jsonrpc":"2.0","id":1,"method":7})");
  EXPECT_EQ(refusal.error.code, kInvalidRequest);
  EXPECT_EQ(refusal.id, RequestId(1));
  EXPECT_TRUE(Mentions(refusal, "Expected a string for 'method', got integer"));
}

TEST(JsonRpcEnvelope, RefusesParamsThatAreNotStructured) {
  for (const std::string_view line : {R"({"jsonrpc":"2.0","id":1,"method":"m","params":5})",
                                      R"({"jsonrpc":"2.0","method":"m","params":"x"})"}) {
    const MessageError refusal = Refusal(line);
    EXPECT_EQ(refusal.error.code, kInvalidRequest) << line;
    EXPECT_TRUE(Mentions(refusal, "Expected an object or an array for 'params'")) << line;
  }
}

TEST(JsonRpcEnvelope, RefusesNullRequestIds) {
  const MessageError refusal = Refusal(R"({"jsonrpc":"2.0","id":null,"method":"ping"})");
  EXPECT_EQ(refusal.error.code, kInvalidRequest);
  EXPECT_FALSE(refusal.id.has_value());
  EXPECT_TRUE(Mentions(refusal, "must not be null"));
}

TEST(JsonRpcEnvelope, RefusesIdsOfOtherTypes) {
  for (const std::string_view id : {"true", "{}", "[1]"}) {
    const std::string line = R"({"jsonrpc":"2.0","method":"ping","id":)" + std::string(id) + "}";
    const MessageError refusal = Refusal(line);
    EXPECT_EQ(refusal.error.code, kInvalidRequest) << line;
    EXPECT_FALSE(refusal.id.has_value()) << line;
    EXPECT_TRUE(Mentions(refusal, "Expected a string or a number for 'id'")) << line;
  }
}

TEST(JsonRpcEnvelope, RefusesAMessageWithoutMethodOrOutcome) {
  const MessageError refusal = Refusal(R"({"jsonrpc":"2.0","id":3})");
  EXPECT_EQ(refusal.error.code, kInvalidRequest);
  EXPECT_EQ(refusal.id, RequestId(3));
  EXPECT_TRUE(Mentions(refusal, "Expected a 'method'"));
}

TEST(JsonRpcEnvelope, RefusesAResponseWithBothOutcomes) {
  const MessageError refusal =
      Refusal(R"({"jsonrpc":"2.0","id":3,"result":{},"error":{"code":1,"message":"x"}})");
  EXPECT_EQ(refusal.error.code, kInvalidRequest);
  EXPECT_TRUE(Mentions(refusal, "either 'result' or 'error'"));
}

TEST(JsonRpcEnvelope, RefusesAResultWithoutId) {
  for (const std::string_view line :
       {R"({"jsonrpc":"2.0","result":{}})", R"({"jsonrpc":"2.0","id":null,"result":{}})"}) {
    const MessageError refusal = Refusal(line);
    EXPECT_EQ(refusal.error.code, kInvalidRequest) << line;
    EXPECT_TRUE(Mentions(refusal, "A result needs a string or number 'id'")) << line;
  }
}

// Without the id: it numbers a request of the server's own, and an error under it would answer
// the client's own request with that number.
TEST(JsonRpcEnvelope, RefusesMalformedErrorObjects) {
  for (const std::string_view error :
       {R"("bad")", R"({"message":"x"})", R"({"code":"1","message":"x"})",
        R"({"code":1.5,"message":"x"})", R"({"code":1})", R"({"code":1,"message":2})",
        R"({"code":99999999999,"message":"x"})",
        R"({"code":18446744073709551615,"message":"x"})"}) {
    const std::string line = R"({"jsonrpc":"2.0","id":8,"error":)" + std::string(error) + "}";
    const MessageError refusal = Refusal(line);
    EXPECT_EQ(refusal.error.code, kInvalidRequest) << line;
    EXPECT_FALSE(refusal.id.has_value()) << line;
  }
  EXPECT_FALSE(Refusal(R"({"jsonrpc":"2.0","id":8,"result":{},"error":{}})").id.has_value());
}

TEST(JsonRpcEnvelope, ClassifiesParsedJsonWithTheSameRules) {
  const Expected<Message, MessageError> batch = MessageFromJson(Json::array());
  ASSERT_FALSE(batch);
  EXPECT_EQ(batch.error().error.code, kInvalidRequest);
  const Expected<Message, MessageError> request =
      MessageFromJson(Json{{"jsonrpc", "2.0"}, {"id", 1}, {"method", "ping"}});
  ASSERT_TRUE(request);
  EXPECT_TRUE(std::holds_alternative<Request>(*request));
}

}  // namespace
}  // namespace dsb::mcp
