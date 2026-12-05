#include "dsb/base/json.h"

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
