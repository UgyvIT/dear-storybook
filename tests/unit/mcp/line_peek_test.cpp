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
        R"({"jsonrpc":"2.0","id":1,"method":7})", R"({"jsonrpc":"2.0","id":1,"method":"x")"}) {
    EXPECT_EQ(PeekLine(line).kind, Kind::kInvalid) << line;
  }
}

}  // namespace
}  // namespace dsb::mcp
