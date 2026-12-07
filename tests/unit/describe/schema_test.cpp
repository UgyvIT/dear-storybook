#include "dsb/describe/schema.h"

#include <cstdint>
#include <string_view>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/reflector.h"

#include "support/field_at.h"
#include "support/golden.h"
#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using dsb::testing::FieldAt;

template <class Props>
Json SchemaOf(std::string_view title) {
  Props defaults;
  return BuildJsonSchema(Reflect(defaults), title, "Sample props for the schema tests.");
}

TEST(BuildJsonSchema, MatchesTheReviewedGoldens) {
  EXPECT_TRUE(testing::MatchesGolden("schema/badge.json",
                                     DumpJsonPretty(SchemaOf<sample::BadgeProps>("Badge"))));
  EXPECT_TRUE(testing::MatchesGolden("schema/card.json",
                                     DumpJsonPretty(SchemaOf<sample::CardProps>("Card"))));
  EXPECT_TRUE(testing::MatchesGolden("schema/table.json",
                                     DumpJsonPretty(SchemaOf<sample::TableProps>("Table"))));
  EXPECT_TRUE(testing::MatchesGolden("schema/settings.json",
                                     DumpJsonPretty(SchemaOf<sample::SettingsProps>("Settings"))));
}

TEST(BuildJsonSchema, DescribesTheRootObject) {
  const Json schema = SchemaOf<sample::BadgeProps>("Badge");
  EXPECT_EQ(schema["$schema"], Json(kJsonSchemaDialect));
  EXPECT_EQ(schema["title"], Json("Badge"));
  EXPECT_EQ(schema["type"], Json("object"));
  EXPECT_EQ(schema["additionalProperties"], Json(false));
  EXPECT_FALSE(schema.contains("required"));  // args are partial overrides
  EXPECT_EQ(schema["x-dsb-cppType"], Json("sample::BadgeProps"));
}

TEST(BuildJsonSchema, PublishesDefaultsAndRanges) {
  const Json width = SchemaOf<sample::BadgeProps>("Badge")["properties"]["maxWidth"];
  EXPECT_EQ(width["type"], Json("number"));
  EXPECT_EQ(width["minimum"], Json(0.0));
  EXPECT_EQ(width["maximum"], Json(400.0));
  EXPECT_EQ(width["default"], Json(0.0));
  EXPECT_EQ(width["x-dsb-unit"], Json("px"));
  EXPECT_EQ(width["x-dsb-control"], Json("slider"));
}

TEST(BuildJsonSchema, UsesMultipleOfOnlyForIntegerSteps) {
  const Json settings = SchemaOf<sample::SettingsProps>("Settings")["properties"];
  EXPECT_EQ(settings["columns"]["multipleOf"], Json(2));
  EXPECT_EQ(settings["columns"]["minimum"], Json(2));
  const Json ratio = SchemaOf<sample::BadgeProps>("Badge")["properties"]["ratio"];
  EXPECT_FALSE(ratio.contains("multipleOf"));
  EXPECT_EQ(ratio["x-dsb-step"], Json(0.05));
}

// The controls step from the minimum: from 3 in steps of 2 they give 3, 5, 7, ..., none of which
// a multipleOf of 2 takes, the default included.
TEST(BuildJsonSchema, UsesMultipleOfOnlyForStepsCountedFromAMultipleOfThem) {
  sample::SettingsProps props;
  FieldTree tree = Reflect(props);
  Field& columns = FieldAt(tree, "/columns");
  columns.meta.min = 3.0;
  const Json odd = BuildFieldSchema(columns);
  EXPECT_FALSE(odd.contains("multipleOf"));
  EXPECT_EQ(odd["x-dsb-step"], Json(2.0));
}

TEST(BuildJsonSchema, BoundsUnsignedFieldsAtZero) {
  const Json limit = SchemaOf<sample::BadgeProps>("Badge")["properties"]["limit"];
  EXPECT_EQ(limit["minimum"], Json(0));
  EXPECT_FALSE(limit.contains("maximum"));  // the limits of int and wider are left out
}

// A value past a narrow type's limits used to pass the schema, and then ApplyJson refused it.
TEST(BuildJsonSchema, BoundsTypesNarrowerThanIntByTheirLimits) {
  sample::SettingsProps props;
  FieldTree tree = Reflect(props);
  Field& opacity = FieldAt(tree, "/opacity");
  const Json schema = BuildFieldSchema(opacity);
  EXPECT_EQ(schema["type"], Json("integer"));
  EXPECT_EQ(schema["minimum"], Json(0));
  EXPECT_EQ(schema["maximum"], Json(255));
  EXPECT_EQ(schema["x-dsb-cppType"], Json("unsigned char"));
  opacity.meta.min = -10.0;
  opacity.meta.max = 300.0;
  const Json wide_range = BuildFieldSchema(opacity);
  EXPECT_EQ(wide_range["minimum"], Json(0));
  EXPECT_EQ(wide_range["maximum"], Json(255));
  opacity.meta.max = 100.0;
  EXPECT_EQ(BuildFieldSchema(opacity)["maximum"], Json(100));
}

// A struct that holds a list of itself used to be expanded without end, until the stack ran out:
// its schema is written out once and then refers to its definition.
TEST(BuildJsonSchema, RefersToARecursiveStructFromItsDefinition) {
  sample::TreeNode root;
  root.children.push_back({.label = "leaf", .children = {}});
  const FieldTree tree = Reflect(root);
  const Json schema = BuildJsonSchema(tree, "Tree", "");
  const Json& node = schema["properties"]["children"]["items"];
  EXPECT_EQ(node["properties"]["label"]["default"], Json("node"));
  EXPECT_EQ(node["properties"]["children"]["items"], Json({{"$ref", "#/$defs/TreeNode"}}));
  EXPECT_EQ(schema["$defs"]["TreeNode"], node);
  EXPECT_EQ(BuildFieldSchema(FieldAt(tree, "/children"))["$defs"]["TreeNode"], node);
  EXPECT_FALSE(SchemaOf<sample::TableProps>("Table").contains("$defs"));
}

TEST(BuildJsonSchema, CarriesPresentationMetadata) {
  const Json settings = SchemaOf<sample::SettingsProps>("Settings")["properties"];
  EXPECT_EQ(settings["columns"]["title"], Json("Columns"));
  EXPECT_EQ(settings["opacity"]["description"], Json("Alpha byte."));
  EXPECT_EQ(settings["id"]["x-dsb-hidden"], Json(true));
  EXPECT_EQ(settings["version"]["readOnly"], Json(true));
}

TEST(BuildJsonSchema, ListsEnumeratorNames) {
  const Json tone = SchemaOf<sample::BadgeProps>("Badge")["properties"]["tone"];
  EXPECT_EQ(DumpJson(tone["enum"]), R"(["Neutral","Info","Success","Warning","Danger"])");
  EXPECT_EQ(tone["default"], Json("Info"));
}

enum class Level : std::uint8_t { kLow = 1, kHigh = 2 };

// 0, which no enumerator is: the very case under test.
struct LevelProps {
  Level level{};  // NOLINT(bugprone-invalid-enum-default-initialization)
};

template <class V>
void Describe(LevelProps& p, V& v) {
  v.field("level", p.level);
}

// A value without an enumerator is written as its number, which the schema of names alone
// refused, its own default first of all.
TEST(BuildJsonSchema, TakesTheNumberOfAnEnumValueWithoutAName) {
  const Json level = SchemaOf<LevelProps>("Level")["properties"]["level"];
  EXPECT_EQ(level["default"], Json(0));
  ASSERT_TRUE(level.contains("anyOf")) << level.dump();
  EXPECT_EQ(DumpJson(level["anyOf"][0]["enum"]), R"(["kLow","kHigh"])");
  EXPECT_EQ(level["anyOf"][1], Json::parse(R"({"type":"integer"})"));
}

TEST(BuildJsonSchema, MakesOptionalsNullable) {
  const Json table = SchemaOf<sample::TableProps>("Table")["properties"];
  EXPECT_EQ(DumpJson(table["highlight"]["type"]), R"(["number","null"])");
  EXPECT_EQ(table["highlight"]["maximum"], Json(100.0));
  EXPECT_TRUE(table["highlight"]["default"].is_null());
  // An enum cannot take the type-array form: null is not one of its names.
  const Json accent = SchemaOf<sample::SettingsProps>("Settings")["properties"]["accent"];
  ASSERT_TRUE(accent.contains("anyOf"));
  EXPECT_EQ(accent["anyOf"][1], Json::parse(R"({"type":"null"})"));
}

TEST(BuildJsonSchema, DescribesListItemsEvenForEmptyLists) {
  sample::TableProps defaults;
  defaults.columns = {};
  const Json schema = BuildJsonSchema(Reflect(defaults), "Table", "");
  const Json items = schema["properties"]["columns"]["items"];
  EXPECT_EQ(items["type"], Json("object"));
  EXPECT_EQ(items["properties"]["width"]["maximum"], Json(600.0));
  EXPECT_EQ(items["properties"]["title"]["default"], Json("Column"));  // a new element's value
  EXPECT_FALSE(schema.contains("description"));
}

TEST(BuildJsonSchema, AcceptsColoursAsArraysOrHexText) {
  const Json accent = SchemaOf<sample::CardProps>("Card")["properties"]["accent"];
  ASSERT_EQ(accent["anyOf"].size(), 2U);
  EXPECT_EQ(accent["anyOf"][0]["minItems"], Json(3));
  EXPECT_EQ(accent["anyOf"][1]["type"], Json("string"));
}

TEST(BuildFieldSchema, DescribesOneField) {
  sample::BadgeProps props;
  const FieldTree tree = Reflect(props);
  const Json text = BuildFieldSchema(FieldAt(tree, "/text"));
  EXPECT_EQ(text["type"], Json("string"));
  EXPECT_EQ(text["default"], Json("Received"));
  EXPECT_EQ(text["x-dsb-cppType"], Json("std::string_view"));
}

}  // namespace
}  // namespace dsb::describe
