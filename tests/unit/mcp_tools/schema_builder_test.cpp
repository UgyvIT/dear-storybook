#include "schema_builder.h"

#include <array>
#include <string_view>

#include <gtest/gtest.h>

namespace dsb::mcp_tools::schema {
namespace {

TEST(SchemaBuilder, DescribesScalars) {
  EXPECT_EQ(String("Story id"), Json::parse(R"({"type": "string", "description": "Story id"})"));
  EXPECT_EQ(Integer(), Json::parse(R"({"type": "integer"})"));
  EXPECT_EQ(IntegerFrom(1), Json::parse(R"({"type": "integer", "minimum": 1})"));
  EXPECT_EQ(IntegerBetween(0, 16),
            Json::parse(R"({"type": "integer", "minimum": 0, "maximum": 16})"));
  EXPECT_EQ(Number(), Json::parse(R"({"type": "number"})"));
  EXPECT_EQ(Boolean(), Json::parse(R"({"type": "boolean"})"));
}

TEST(SchemaBuilder, ListsEnumValuesInOrder) {
  constexpr std::array<std::string_view, 2> kKinds{"smoke", "snapshot"};
  EXPECT_EQ(Enum(kKinds), Json::parse(R"({"type": "string", "enum": ["smoke", "snapshot"]})"));
}

TEST(SchemaBuilder, DescribesArraysAndFreeFormValues) {
  EXPECT_EQ(ArrayOf(String()), Json::parse(R"({"type": "array", "items": {"type": "string"}})"));
  EXPECT_EQ(AnyObject(), Json::parse(R"({"type": "object"})"));
  EXPECT_EQ(AnyValue("Anything"), Json::parse(R"({"description": "Anything"})"));
}

TEST(SchemaBuilder, ClosesObjectsAndListsTheRequiredMembers) {
  EXPECT_EQ(Object({{"story", String()}, {"mode", String(), kOptional}}),
            Json::parse(R"({"type": "object",
                            "properties": {"story": {"type": "string"},
                                           "mode": {"type": "string"}},
                            "required": ["story"],
                            "additionalProperties": false})"));
}

TEST(SchemaBuilder, LeavesOutAnEmptyRequiredList) {
  EXPECT_FALSE(Object({{"filter", String(), kOptional}}).contains("required"));
  EXPECT_EQ(Object({}), Json::parse(R"({"type": "object", "properties": {},
                                        "additionalProperties": false})"));
}

TEST(SchemaBuilder, KeepsTheDeclarationOrderOfMembers) {
  const Json object = Object({{"zeta", String()}, {"alpha", String()}});
  EXPECT_EQ(object.at("properties").begin().key(), "zeta");
}

}  // namespace
}  // namespace dsb::mcp_tools::schema
