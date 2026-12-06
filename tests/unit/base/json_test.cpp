#include "dsb/base/json.h"

#include <cstddef>
#include <string>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

namespace dsb {
namespace {

TEST(ParseJson, ParsesValidDocuments) {
  const Expected<Json> parsed = ParseJson(R"({"story": "a--b", "scale": 150})");
  ASSERT_TRUE(parsed) << parsed.error().ToString();
  EXPECT_EQ(parsed->at("story"), "a--b");
  EXPECT_EQ(parsed->at("scale"), 150);
}

TEST(ParseJson, ReportsPositionOfSyntaxErrors) {
  const Expected<Json> parsed = ParseJson("{\"a\": 1,\n \"b\": }");
  ASSERT_FALSE(parsed);
  EXPECT_EQ(parsed.error().code, ErrorCode::kParse);
  EXPECT_NE(parsed.error().message.find("line 2"), std::string::npos) << parsed.error().message;
  EXPECT_EQ(parsed.error().message.find("[json.exception"), std::string::npos);
  EXPECT_EQ(parsed.error().context.rfind("byte ", 0), 0U);
}

TEST(ParseJson, RejectsEmptyInput) {
  EXPECT_FALSE(ParseJson(""));
}

// nlohmann reports a number too big for a double as out_of_range, not as a parse error.
TEST(ParseJson, RefusesNumbersTooBigForADouble) {
  for (const char* const text : {"1e400", R"({"x": [-1e999]})"}) {
    const Expected<Json> parsed = ParseJson(text);
    ASSERT_FALSE(parsed) << text;
    EXPECT_EQ(parsed.error().code, ErrorCode::kParse);
    EXPECT_EQ(parsed.error().message.find("[json.exception"), std::string::npos)
        << parsed.error().message;
  }
}

// Copying a value and writing it recurse once per level, so a document nested deep enough to
// overflow the stack is refused as it is read. Brackets inside strings are text.
TEST(ParseJson, RefusesDocumentsNestedTooDeep) {
  const auto nested = [](std::size_t depth) {
    return std::string(depth, '[') + std::string(depth, ']');
  };
  const Expected<Json> deep = ParseJson(nested(100000));
  ASSERT_FALSE(deep);
  EXPECT_EQ(deep.error().code, ErrorCode::kParse);
  EXPECT_FALSE(ParseJson(nested(kMaxJsonDepth + 1)));
  EXPECT_TRUE(ParseJson(nested(kMaxJsonDepth)));
  EXPECT_TRUE(ParseJson(R"({"a": "[[[[\"{{{{"})"));
  EXPECT_EQ(JsonNestingDepth(R"([{"a": "]]]\"[[[", "b": [[1]]}])"), 4U);
}

TEST(DumpJson, ProducesASingleLineEvenForMultilineStrings) {
  const Json value = {{"text", "line one\nline two"}, {"n", 1}};
  const std::string dumped = DumpJson(value);
  EXPECT_EQ(dumped.find('\n'), std::string::npos);
  EXPECT_EQ(dumped, R"({"text":"line one\nline two","n":1})");
}

TEST(DumpJson, PreservesInsertionOrder) {
  Json value = Json::object();
  value["zeta"] = 1;
  value["alpha"] = 2;
  EXPECT_EQ(DumpJson(value), R"({"zeta":1,"alpha":2})");
}

TEST(DumpJson, ReplacesInvalidUtf8InsteadOfThrowing) {
  const Json value = std::string("bad \xFF byte");
  EXPECT_EQ(DumpJson(value), "\"bad \xEF\xBF\xBD byte\"");
}

TEST(DumpJsonPretty, IndentsWithTwoSpacesAndEndsWithNewline) {
  const Json value = {{"a", 1}};
  EXPECT_EQ(DumpJsonPretty(value), "{\n  \"a\": 1\n}\n");
}

TEST(JsonPointerAppend, EscapesTildeAndSlash) {
  EXPECT_EQ(JsonPointerAppend("", "args"), "/args");
  EXPECT_EQ(JsonPointerAppend("/args", "a/b~c"), "/args/a~1b~0c");
}

TEST(JsonTypeName, NamesEveryType) {
  EXPECT_EQ(JsonTypeName(Json(nullptr)), "null");
  EXPECT_EQ(JsonTypeName(Json(true)), "boolean");
  EXPECT_EQ(JsonTypeName(Json(3)), "integer");
  EXPECT_EQ(JsonTypeName(Json(3.5)), "number");
  EXPECT_EQ(JsonTypeName(Json("x")), "string");
  EXPECT_EQ(JsonTypeName(Json::array()), "array");
  EXPECT_EQ(JsonTypeName(Json::object()), "object");
}

}  // namespace
}  // namespace dsb
