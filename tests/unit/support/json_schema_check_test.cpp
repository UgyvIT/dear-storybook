#include "support/json_schema_check.h"

#include <string>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

namespace dsb::testing {
namespace {

const char* const kPersonSchema = R"({
  "type": "object",
  "properties": {
    "name": {"type": "string", "minLength": 1, "description": "Who"},
    "age": {"type": "integer", "minimum": 0, "maximum": 150},
    "tags": {"type": "array", "items": {"type": "string"}, "maxItems": 2},
    "role": {"enum": ["admin", "user"]}
  },
  "required": ["name"],
  "additionalProperties": false
})";

Json Person() {
  return Json::parse(kPersonSchema);
}

TEST(MatchesSchema, AcceptsAMatchingValue) {
  EXPECT_TRUE(MatchesSchema(Json::parse(R"({"name": "Ada", "age": 36, "tags": ["x"]})"), Person()));
  EXPECT_TRUE(MatchesSchema(Json::parse(R"({"name": "Ada", "role": "admin"})"), Person()));
}

TEST(MatchesSchema, NamesAMissingRequiredMember) {
  const ::testing::AssertionResult result = MatchesSchema(Json::parse(R"({"age": 3})"), Person());
  EXPECT_FALSE(result);
  EXPECT_NE(std::string(result.message()).find("'name' is missing"), std::string::npos);
}

TEST(MatchesSchema, RefusesUnknownMembersWhenAdditionalPropertiesIsFalse) {
  const ::testing::AssertionResult result =
      MatchesSchema(Json::parse(R"({"name": "Ada", "nick": "A"})"), Person());
  EXPECT_FALSE(result);
  EXPECT_NE(std::string(result.message()).find("/nick"), std::string::npos) << result.message();
}

TEST(MatchesSchema, ChecksTypesBoundsAndEnumsAtTheirPointer) {
  EXPECT_FALSE(MatchesSchema(Json::parse(R"({"name": 3})"), Person()));
  EXPECT_FALSE(MatchesSchema(Json::parse(R"({"name": "Ada", "age": 2.5})"), Person()));
  EXPECT_FALSE(MatchesSchema(Json::parse(R"({"name": "Ada", "age": -1})"), Person()));
  EXPECT_FALSE(MatchesSchema(Json::parse(R"({"name": ""})"), Person()));
  EXPECT_FALSE(MatchesSchema(Json::parse(R"({"name": "Ada", "role": "root"})"), Person()));
  const ::testing::AssertionResult result =
      MatchesSchema(Json::parse(R"({"name": "Ada", "tags": ["a", 1]})"), Person());
  EXPECT_FALSE(result);
  EXPECT_NE(std::string(result.message()).find("/tags/1"), std::string::npos) << result.message();
}

// As JSON Schema does, and the MCP clients that check against it: "\xC3\xA9" is one character, é,
// in two bytes.
TEST(MatchesSchema, CountsTheCharactersOfAStringNotItsBytes) {
  const Json schema = Json::parse(R"({"type": "string", "minLength": 2})");
  EXPECT_FALSE(MatchesSchema("\xC3\xA9", schema));
  EXPECT_TRUE(MatchesSchema("\xC3\xA9\xC3\xA9", schema));
}

TEST(MatchesSchema, CountsArrayItems) {
  EXPECT_FALSE(MatchesSchema(Json::parse(R"({"name": "Ada", "tags": ["a", "b", "c"]})"), Person()));
  EXPECT_FALSE(MatchesSchema(Json::array(), Json::parse(R"({"type": "array", "minItems": 1})")));
}

TEST(MatchesSchema, AcceptsAListOfTypesAndConst) {
  const Json schema = Json::parse(R"({"type": ["string", "null"]})");
  EXPECT_TRUE(MatchesSchema(nullptr, schema));
  EXPECT_TRUE(MatchesSchema("x", schema));
  EXPECT_FALSE(MatchesSchema(1, schema));
  EXPECT_FALSE(MatchesSchema("b", Json::parse(R"({"const": "a"})")));
}

TEST(MatchesSchema, TreatsIntegersAsNumbers) {
  EXPECT_TRUE(MatchesSchema(3, Json::parse(R"({"type": "number"})")));
}

TEST(MatchesSchema, ChecksAdditionalPropertiesAgainstASchema) {
  const Json map =
      Json::parse(R"({"type": "object", "additionalProperties": {"type": "integer"}})");
  EXPECT_TRUE(MatchesSchema(Json::parse(R"({"a": 1, "b": 2})"), map));
  EXPECT_FALSE(MatchesSchema(Json::parse(R"({"a": "1"})"), map));
}

TEST(MatchesSchema, RefusesKeywordsItCannotCheck) {
  const ::testing::AssertionResult result =
      MatchesSchema("x", Json::parse(R"({"type": "string", "pattern": "^x$"})"));
  EXPECT_FALSE(result);
  EXPECT_NE(std::string(result.message()).find("unsupported keyword 'pattern'"), std::string::npos);
}

// Wherever they are: in a property the value leaves out, or the items of an empty array.
TEST(MatchesSchema, RefusesKeywordsItCannotCheckWhereNoValueReaches) {
  const Json optional_member = Json::parse(
      R"({"type": "object", "properties": {"url": {"type": "string", "pattern": "^https://"}}})");
  const ::testing::AssertionResult member = MatchesSchema(Json::object(), optional_member);
  EXPECT_FALSE(member);
  EXPECT_NE(std::string(member.message()).find("'/properties/url': unsupported keyword 'pattern'"),
            std::string::npos)
      << member.message();
  const Json list = Json::parse(R"({"type": "array", "items": {"format": "uri"}})");
  EXPECT_FALSE(MatchesSchema(Json::array(), list));
}

}  // namespace
}  // namespace dsb::testing
