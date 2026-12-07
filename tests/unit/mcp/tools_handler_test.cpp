// tools/list and tools/call through the server: listing, results, error results and the
// protocol errors of malformed calls.

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/error.h"
#include "dsb/base/utf8.h"
#include "dsb/mcp/json_rpc.h"
#include "dsb/mcp/server.h"
#include "dsb/mcp/tool.h"

#include "support/expected_access.h"
#include "support/mcp_client.h"

namespace dsb::mcp {
namespace {

using dsb::testing::ValueOf;
using testing::Call;
using testing::CallError;
using testing::Stateless;

ToolHandler Returning(ToolResult result) {
  return [result = std::move(result)](const Json&) { return result; };
}

Tool EchoTool() {
  return Tool{
      .name = "echo",
      .title = "Echo",
      .description = "Returns its arguments.",
      .input_schema = {{"type", "object"}, {"properties", {{"text", {{"type", "string"}}}}}},
      .output_schema = {{"type", "object"}},
      .handler = [](const Json& arguments) { return ToolResult::Success({{"echo", arguments}}); }};
}

Tool NamedTool(std::string name, ToolHandler handler) {
  return Tool{.name = std::move(name), .handler = std::move(handler)};
}

class ToolsHandlerTest : public ::testing::Test {
 protected:
  ToolsHandlerTest() { EXPECT_TRUE(server_.AddTool(EchoTool())); }

  void Add(Tool tool) { EXPECT_TRUE(server_.AddTool(std::move(tool))); }

  [[nodiscard]] static Json CallParams(std::string_view name, Json arguments = nullptr) {
    Json params = {{"name", name}};
    if (!arguments.is_null()) {
      params["arguments"] = std::move(arguments);
    }
    return params;
  }

  [[nodiscard]] Json CallTool(std::string_view name, Json arguments = nullptr) {
    return Call(server_, "tools/call", CallParams(name, std::move(arguments)));
  }

  [[nodiscard]] Json CallToolError(std::string_view name, Json arguments) {
    return CallError(server_, "tools/call", CallParams(name, std::move(arguments)));
  }

  Server server_{testing::TestServerInfo()};
};

TEST(ToolsCapability, HidesToolMethodsUntilAToolIsRegistered) {
  Server server(testing::TestServerInfo());
  EXPECT_EQ(CallError(server, "tools/list").at("code"), kMethodNotFound);
  EXPECT_EQ(CallError(server, "tools/call", {{"name", "echo"}}).at("code"), kMethodNotFound);
  EXPECT_FALSE(Call(server, "server/discover").at("capabilities").contains("tools"));
  ASSERT_TRUE(server.AddTool(EchoTool()));
  EXPECT_EQ(Call(server, "server/discover").at("capabilities").at("tools"),
            (Json{{"listChanged", false}}));
}

TEST_F(ToolsHandlerTest, ListsToolsInRegistrationOrder) {
  Add(NamedTool("zeta", Returning({})));
  Add(NamedTool("alpha", Returning({})));
  const Json tools = Call(server_, "tools/list").at("tools");
  ASSERT_EQ(tools.size(), 3U);
  EXPECT_EQ(tools.at(0).at("name"), "echo");
  EXPECT_EQ(tools.at(1).at("name"), "zeta");
  EXPECT_EQ(tools.at(2).at("name"), "alpha");
}

TEST_F(ToolsHandlerTest, DescribesEachTool) {
  const Json tool = Call(server_, "tools/list").at("tools").at(0);
  EXPECT_EQ(tool, (Json{{"name", "echo"},
                        {"title", "Echo"},
                        {"description", "Returns its arguments."},
                        {"inputSchema", EchoTool().input_schema},
                        {"outputSchema", {{"type", "object"}}},
                        {"annotations",
                         {{"readOnlyHint", true},
                          {"destructiveHint", false},
                          {"idempotentHint", true},
                          {"openWorldHint", false}}}}));
}

TEST_F(ToolsHandlerTest, DescribesAToolWithoutSchemasOrTexts) {
  Tool tool = NamedTool("bare", Returning({}));
  tool.annotations = {.read_only = false, .destructive = true, .idempotent = false};
  Add(std::move(tool));
  const Json listed = Call(server_, "tools/list").at("tools").at(1);
  EXPECT_EQ(listed, (Json{{"name", "bare"},
                          {"inputSchema", {{"type", "object"}, {"additionalProperties", false}}},
                          {"annotations",
                           {{"readOnlyHint", false},
                            {"destructiveHint", true},
                            {"idempotentHint", false},
                            {"openWorldHint", false}}}}));
}

TEST_F(ToolsHandlerTest, MarksTheListCacheable) {
  const Json result = Call(server_, "tools/list", Stateless("2026-07-28"));
  EXPECT_EQ(result.at("ttlMs"), 0);
  EXPECT_EQ(result.at("cacheScope"), "private");
  EXPECT_EQ(result.at("resultType"), "complete");
}

TEST_F(ToolsHandlerTest, RefusesACursor) {
  const Json unknown = CallError(server_, "tools/list", {{"cursor", "page-2"}});
  EXPECT_EQ(unknown.at("code"), kInvalidParams);
  EXPECT_EQ(unknown.at("data"), (Json{{"context", "/params/cursor"}}));
  EXPECT_EQ(CallError(server_, "tools/list", {{"cursor", 2}}).at("code"), kInvalidParams);
  EXPECT_TRUE(Call(server_, "tools/list", {{"cursor", nullptr}}).contains("tools"));
}

TEST_F(ToolsHandlerTest, ReturnsStructuredContentAndTheSameJsonAsText) {
  const Json result = CallTool("echo", {{"text", "hi"}});
  const Json structured = {{"echo", {{"text", "hi"}}}};
  EXPECT_EQ(result.at("structuredContent"), structured);
  EXPECT_EQ(result.at("content"), (Json{{{"type", "text"}, {"text", DumpJson(structured)}}}));
  EXPECT_FALSE(result.contains("isError"));
  EXPECT_EQ(result.at("resultType"), "complete");
  EXPECT_FALSE(result.contains("ttlMs"));
}

TEST_F(ToolsHandlerTest, PassesAnEmptyObjectWithoutArguments) {
  EXPECT_EQ(CallTool("echo").at("structuredContent"), (Json{{"echo", Json::object()}}));
  EXPECT_EQ(CallTool("echo", Json()).at("structuredContent"), (Json{{"echo", Json::object()}}));
}

TEST_F(ToolsHandlerTest, AppendsImageAndTextBlocksAfterTheStructuredText) {
  Add(NamedTool("shot", Returning(ToolResult::Success({{"width", 2}},
                                                      {ContentBlock::Image({0x89, 'P', 'N', 'G'}),
                                                       ContentBlock::Text("note")}))));
  const Json content = CallTool("shot").at("content");
  ASSERT_EQ(content.size(), 3U);
  EXPECT_EQ(content.at(0).at("text"), R"({"width":2})");
  EXPECT_EQ(content.at(1),
            (Json{{"type", "image"}, {"data", "iVBORw=="}, {"mimeType", "image/png"}}));
  EXPECT_EQ(content.at(2), (Json{{"type", "text"}, {"text", "note"}}));
}

TEST_F(ToolsHandlerTest, ReturnsOnlyTheExtraContentWithoutStructuredContent) {
  Add(NamedTool("plain", Returning(ToolResult::Success(nullptr, {ContentBlock::Text("only")}))));
  const Json result = CallTool("plain");
  EXPECT_EQ(result.at("content"), (Json{{{"type", "text"}, {"text", "only"}}}));
  EXPECT_FALSE(result.contains("structuredContent"));
}

TEST_F(ToolsHandlerTest, TurnsAToolErrorIntoAnErrorResult) {
  Add(NamedTool("fail", [](const Json&) -> ToolResult {
    throw ToolError(ErrorCode::kNotFound, "Unknown story 'x'", "/story");
  }));
  const Json result = CallTool("fail");
  EXPECT_EQ(result.at("isError"), true);
  EXPECT_FALSE(result.contains("structuredContent"));
  ASSERT_EQ(result.at("content").size(), 1U);
  EXPECT_EQ(
      ValueOf(ParseJson(result.at("content")[0].at("text").get<std::string>())),
      (Json{{"error",
             {{"code", "not_found"}, {"message", "Unknown story 'x'"}, {"context", "/story"}}}}));
}

TEST_F(ToolsHandlerTest, ReportsAFailureResultLikeAToolError) {
  Add(NamedTool("fail", Returning(ToolResult::Failure(
                            {.code = ErrorCode::kInvalidArgument, .message = "Bad mode"}))));
  const Json result = CallTool("fail");
  EXPECT_EQ(result.at("isError"), true);
  EXPECT_EQ(result.at("content")[0].at("text"),
            R"({"error":{"code":"invalid_argument","message":"Bad mode"}})");
}

TEST_F(ToolsHandlerTest, TurnsOtherExceptionsIntoAnInternalErrorAndStaysUsable) {
  Add(NamedTool("crash", [](const Json&) -> ToolResult { throw std::runtime_error("boom"); }));
  const Json error = CallToolError("crash", Json::object());
  EXPECT_EQ(error.at("code"), kInternalError);
  EXPECT_EQ(error.at("message"), "Internal error while handling 'tools/call': boom");
  EXPECT_EQ(CallTool("echo").at("resultType"), "complete");
}

TEST_F(ToolsHandlerTest, RefusesArgumentsThatAreNotAnObject) {
  for (const Json& arguments : {Json("text"), Json::array({1}), Json(5)}) {
    const Json error = CallToolError("echo", arguments);
    EXPECT_EQ(error.at("code"), kInvalidParams);
    EXPECT_EQ(error.at("data"), (Json{{"context", "/params/arguments"}}));
  }
  EXPECT_EQ(CallToolError("echo", "x").at("message"),
            "Expected an object for 'arguments', got string");
}

TEST_F(ToolsHandlerTest, RefusesAMissingOrMistypedName) {
  const Json missing = CallError(server_, "tools/call", Json::object());
  EXPECT_EQ(missing.at("code"), kInvalidParams);
  EXPECT_EQ(missing.at("message"), "Missing required 'name'");
  EXPECT_EQ(missing.at("data"), (Json{{"context", "/params/name"}}));
  EXPECT_EQ(CallError(server_, "tools/call", {{"name", 5}}).at("code"), kInvalidParams);
}

TEST_F(ToolsHandlerTest, RefusesAnUnknownToolWithASuggestion) {
  const Json error = CallToolError("ecoh", Json::object());
  EXPECT_EQ(error.at("code"), kInvalidParams);
  EXPECT_EQ(error.at("message"), "Unknown tool 'ecoh'; did you mean 'echo'?");
  EXPECT_EQ(error.at("data"), (Json{{"context", "/params/name"}}));
}

TEST_F(ToolsHandlerTest, RefusesStructuredContentThatIsNotAnObject) {
  Add(NamedTool("array", Returning(ToolResult::Success(Json::array({1, 2})))));
  const Json error = CallToolError("array", Json::object());
  EXPECT_EQ(error.at("code"), kInternalError);
  EXPECT_EQ(error.at("message"),
            "Tool 'array' returned structured content that is not a JSON object");
}

TEST_F(ToolsHandlerTest, ReplacesInvalidUtf8InToolOutput) {
  Add(NamedTool("bytes", Returning(ToolResult::Success({{"name", "a\xff"}}))));
  const std::optional<std::string> reply =
      server_.HandleLine(DumpJson(testing::RequestJson("tools/call", {{"name", "bytes"}})));
  ASSERT_TRUE(reply.has_value());
  EXPECT_TRUE(utf8::IsValid(reply.value_or("")));
  EXPECT_NE(reply.value_or("").find("a\uFFFD"), std::string::npos) << reply.value_or("");
}

TEST_F(ToolsHandlerTest, ServesStatelessCalls) {
  Json params = Stateless("2026-07-28", CallParams("echo", {{"text", "x"}}));
  const Json result = Call(server_, "tools/call", std::move(params));
  EXPECT_EQ(result.at("structuredContent"), (Json{{"echo", {{"text", "x"}}}}));
}

}  // namespace
}  // namespace dsb::mcp
