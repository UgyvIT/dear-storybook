#include "dsb/mcp/line_peek.h"

#include <cstddef>
#include <string>

#include <gtest/gtest.h>

namespace dsb::mcp {
namespace {

using Kind = LinePeek::Kind;

TEST(PeekLine, ReadsARequestAndItsTool) {
  const LinePeek peek = PeekLine(
      R"({"jsonrpc":"2.0","id":7,"method":"tools/call","params":{"name":"render","arguments":{"story":"x"}}})");
  EXPECT_EQ(peek.kind, Kind::kRequest);
  EXPECT_EQ(peek.id, Json(7));
  EXPECT_EQ(peek.method, "tools/call");
  EXPECT_EQ(peek.tool, "render");
}

TEST(PeekLine, KeepsStringIdsApartFromNumbers) {
  const LinePeek peek = PeekLine(R"({"jsonrpc":"2.0","id":"7","method":"ping"})");
  EXPECT_EQ(peek.kind, Kind::kRequest);
  EXPECT_EQ(peek.id, Json("7"));
  EXPECT_TRUE(peek.tool.empty());
}

TEST(PeekLine, NamesAToolOnlyForToolCalls) {
  EXPECT_TRUE(PeekLine(R"({"jsonrpc":"2.0","id":1,"method":"prompts/get","params":{"name":"x"}})")
                  .tool.empty());
}

TEST(PeekLine, ReadsNotifications) {
  const LinePeek peek = PeekLine(R"({"jsonrpc":"2.0","method":"notifications/initialized"})");
  EXPECT_EQ(peek.kind, Kind::kNotification);
  EXPECT_TRUE(peek.id.is_null());
  EXPECT_EQ(peek.method, "notifications/initialized");
}

TEST(PeekLine, ReadsResponsesWithoutKeepingTheirResult) {
  const std::string image(std::size_t{1} << 20U, 'A');
  const LinePeek success =
      PeekLine(R"({"jsonrpc":"2.0","id":3,"result":{"content":[{"data":")" + image + R"("}]}})");
  EXPECT_EQ(success.kind, Kind::kResponse);
  EXPECT_EQ(success.id, Json(3));
  EXPECT_TRUE(success.method.empty());
  const LinePeek failure =
      PeekLine(R"({"jsonrpc":"2.0","id":"a","error":{"code":-32601,"message":"no"}})");
  EXPECT_EQ(failure.kind, Kind::kResponse);
  EXPECT_EQ(failure.id, Json("a"));
}

TEST(PeekLine, CallsAnythingElseInvalid) {
  for (const char* line :
       {"", "not json", "[]", R"([{"jsonrpc":"2.0","id":1,"method":"ping"}])", "42",
        R"({"jsonrpc":"2.0","id":1})", R"({"jsonrpc":"2.0","id":null,"error":{"code":1}})",
        R"({"jsonrpc":"2.0","id":1,"method":7})", R"({"jsonrpc":"2.0","id":1,"method":"x")",
        // The server reads a message with a method as a call, whatever else it holds: this one
        // it refuses as a request, not as a response.
        R"({"jsonrpc":"2.0","id":1,"method":5,"result":{}})"}) {
    EXPECT_EQ(PeekLine(line).kind, Kind::kInvalid) << line;
  }
}

// The worker refuses these with an error that has no id, so the supervisor must not wait for an
// answer by their id; the server refuses them instead.
TEST(PeekLine, CallsIdsOfOtherTypesInvalid) {
  for (const char* line : {R"({"jsonrpc":"2.0","id":true,"method":"ping"})",
                           R"({"jsonrpc":"2.0","id":{},"method":"ping"})",
                           R"({"jsonrpc":"2.0","id":[1],"result":{}})"}) {
    EXPECT_EQ(PeekLine(line).kind, Kind::kInvalid) << line;
  }
}

// Copying an id nested this deep would overflow the stack.
TEST(PeekLine, CallsLinesNestedTooDeepInvalid) {
  const std::string deep = R"({"jsonrpc":"2.0","method":"ping","id":)" + std::string(100000, '[')
                           + std::string(100000, ']') + "}";
  EXPECT_EQ(PeekLine(deep).kind, Kind::kInvalid);
}

}  // namespace
}  // namespace dsb::mcp
