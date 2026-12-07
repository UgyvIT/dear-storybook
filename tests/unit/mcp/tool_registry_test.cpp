// Tool registration rules and the small value types tools are built from.

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/error.h"
#include "dsb/mcp/content.h"
#include "dsb/mcp/tool.h"

namespace dsb::mcp {
namespace {

Tool MakeTool(std::string name) {
  return Tool{.name = std::move(name), .handler = [](const Json&) { return ToolResult{}; }};
}

// The error of registering `tool`; the test fails if it is accepted.
Error Refusal(ToolRegistry& registry, Tool tool) {
  Expected<void> added = registry.Add(std::move(tool));
  if (added) {
    ADD_FAILURE() << "accepted";
    return {};
  }
  return std::move(added).error();
}

TEST(ToolRegistry, AcceptsNamesFromTheAllowedCharacters) {
  ToolRegistry registry;
  for (const std::string& name : {std::string("a"), std::string("get_story"),
                                  std::string("ns.tool-2"), std::string(128, 'x')}) {
    EXPECT_TRUE(registry.Add(MakeTool(name))) << name;
  }
  EXPECT_EQ(registry.Tools().size(), 4U);
}

TEST(ToolRegistry, RefusesOtherNames) {
  ToolRegistry registry;
  for (const std::string& name : {std::string(), std::string("has space"), std::string("a/b"),
                                  std::string("\xc3\xa9t\xc3\xa9"), std::string(129, 'x')}) {
    const Error error = Refusal(registry, MakeTool(name));
    EXPECT_EQ(error.code, ErrorCode::kInvalidArgument) << name;
    EXPECT_NE(error.message.find("Invalid tool name"), std::string::npos) << error.message;
  }
  EXPECT_TRUE(registry.Empty());
}

TEST(ToolRegistry, RefusesADuplicateNameAndKeepsTheFirst) {
  ToolRegistry registry;
  ASSERT_TRUE(registry.Add(MakeTool("render")));
  Tool second = MakeTool("render");
  second.title = "Second";
  EXPECT_EQ(Refusal(registry, std::move(second)).message,
            "A tool named 'render' is already registered");
  ASSERT_EQ(registry.Tools().size(), 1U);
  EXPECT_EQ(registry.Tools()[0].title, "");
}

TEST(ToolRegistry, RefusesAToolWithoutHandler) {
  ToolRegistry registry;
  EXPECT_EQ(Refusal(registry, Tool{.name = "idle", .handler = nullptr}).message,
            "Tool 'idle' has no handler");
}

TEST(ToolRegistry, RequiresObjectSchemas) {
  ToolRegistry registry;
  for (const Json& schema :
       {Json{{"type", "string"}}, Json::array(), Json{{"properties", Json::object()}}, Json(1)}) {
    Tool tool = MakeTool("t");
    tool.input_schema = schema;
    EXPECT_EQ(Refusal(registry, std::move(tool)).code, ErrorCode::kInvalidArgument)
        << DumpJson(schema);
  }
  Tool tool = MakeTool("t");
  tool.output_schema = "object";
  EXPECT_EQ(Refusal(registry, std::move(tool)).code, ErrorCode::kInvalidArgument);
  Tool valid = MakeTool("t");
  valid.input_schema = {{"type", "object"}};
  valid.output_schema = {{"type", "object"}};
  EXPECT_TRUE(registry.Add(std::move(valid)));
}

TEST(ToolRegistry, FindsToolsAndNamesThemInOrder) {
  ToolRegistry registry;
  ASSERT_TRUE(registry.Add(MakeTool("b")));
  ASSERT_TRUE(registry.Add(MakeTool("a")));
  ASSERT_NE(registry.Find("a"), nullptr);
  EXPECT_EQ(registry.Find("a")->name, "a");
  EXPECT_EQ(registry.Find("c"), nullptr);
  EXPECT_EQ(registry.Names(), (std::vector<std::string_view>{"b", "a"}));
}

TEST(ToolError, CarriesItsErrorThroughCopies) {
  const ToolError error(ErrorCode::kNotFound, "Unknown story", "/story");
  const ToolError copy = error;  // NOLINT(performance-unnecessary-copy-initialization)
  EXPECT_EQ(copy.Details(),
            (Error{.code = ErrorCode::kNotFound, .message = "Unknown story", .context = "/story"}));
  EXPECT_STREQ(copy.what(), "Unknown story");
  EXPECT_EQ(ToolError(Error{.code = ErrorCode::kIo, .message = "x"}).Details().code,
            ErrorCode::kIo);
}

TEST(ToolResult, BuildsSuccessesAndFailures) {
  const ToolResult success = ToolResult::Success({{"a", 1}}, {ContentBlock::Text("t")});
  EXPECT_FALSE(success.is_error);
  EXPECT_EQ(success.structured, (Json{{"a", 1}}));
  EXPECT_EQ(success.extra_content.size(), 1U);
  const ToolResult failure =
      ToolResult::Failure({.code = ErrorCode::kUnsupported, .message = "No GUI"});
  EXPECT_TRUE(failure.is_error);
  EXPECT_EQ(failure.structured,
            (Json{{"error", {{"code", "unsupported"}, {"message", "No GUI"}}}}));
}

TEST(ContentBlock, BuildsTextAndImageBlocks) {
  const ContentBlock text = ContentBlock::Text("hello");
  EXPECT_EQ(text.type, ContentBlock::Type::kText);
  EXPECT_EQ(text.text, "hello");
  const ContentBlock png = ContentBlock::Image({1, 2});
  EXPECT_EQ(png.type, ContentBlock::Type::kImage);
  EXPECT_EQ(png.mime_type, "image/png");
  EXPECT_EQ(png.data, (std::vector<std::uint8_t>{1, 2}));
  EXPECT_EQ(ContentBlock::Image({}, "image/jpeg").mime_type, "image/jpeg");
}

}  // namespace
}  // namespace dsb::mcp
