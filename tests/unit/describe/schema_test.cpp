#include "dsb/describe/schema.h"

#include <cstdint>
#include <string_view>
#include <vector>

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
  EXPECT_EQ(schema.at("$schema"), Json(kJsonSchemaDialect));
  EXPECT_EQ(schema.at("title"), Json("Badge"));
  EXPECT_EQ(schema.at("type"), Json("object"));
  EXPECT_EQ(schema.at("additionalProperties"), Json(false));
  EXPECT_FALSE(schema.contains("required"));  // args are partial overrides
  EXPECT_EQ(schema.at("x-dsb-cppType"), Json("sample::BadgeProps"));
}

TEST(BuildJsonSchema, PublishesDefaultsAndRanges) {
  const Json width = SchemaOf<sample::BadgeProps>("Badge")["properties"]["maxWidth"];
  EXPECT_EQ(width.at("type"), Json("number"));
  EXPECT_EQ(width.at("minimum"), Json(0.0));
  EXPECT_EQ(width.at("maximum"), Json(400.0));
  EXPECT_EQ(width.at("default"), Json(0.0));
  EXPECT_EQ(width.at("x-dsb-unit"), Json("px"));
  EXPECT_EQ(width.at("x-dsb-control"), Json("slider"));
}

TEST(BuildJsonSchema, UsesMultipleOfOnlyForIntegerSteps) {
  const Json settings = SchemaOf<sample::SettingsProps>("Settings")["properties"];
  EXPECT_EQ(settings.at("columns").at("multipleOf"), Json(2));
  EXPECT_EQ(settings.at("columns").at("minimum"), Json(2));
  const Json ratio = SchemaOf<sample::BadgeProps>("Badge")["properties"]["ratio"];
  EXPECT_FALSE(ratio.contains("multipleOf"));
  EXPECT_EQ(ratio.at("x-dsb-step"), Json(0.05));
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
  EXPECT_EQ(odd.at("x-dsb-step"), Json(2.0));
}

TEST(BuildJsonSchema, BoundsUnsignedFieldsAtZero) {
  const Json limit = SchemaOf<sample::BadgeProps>("Badge")["properties"]["limit"];
  EXPECT_EQ(limit.at("minimum"), Json(0));
  EXPECT_FALSE(limit.contains("maximum"));  // the limits of int and wider are left out
}

// A value past a narrow type's limits used to pass the schema, and then ApplyJson refused it.
TEST(BuildJsonSchema, BoundsTypesNarrowerThanIntByTheirLimits) {
  sample::SettingsProps props;
  FieldTree tree = Reflect(props);
  Field& opacity = FieldAt(tree, "/opacity");
  const Json schema = BuildFieldSchema(opacity);
  EXPECT_EQ(schema.at("type"), Json("integer"));
  EXPECT_EQ(schema.at("minimum"), Json(0));
  EXPECT_EQ(schema.at("maximum"), Json(255));
  EXPECT_EQ(schema.at("x-dsb-cppType"), Json("unsigned char"));
  opacity.meta.min = -10.0;
  opacity.meta.max = 300.0;
  const Json wide_range = BuildFieldSchema(opacity);
  EXPECT_EQ(wide_range.at("minimum"), Json(0));
  EXPECT_EQ(wide_range.at("maximum"), Json(255));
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
  const Json& node = schema.at("properties").at("children").at("items");
  EXPECT_EQ(node.at("properties").at("label").at("default"), Json("node"));
  EXPECT_EQ(node.at("properties").at("children").at("items"), Json({{"$ref", "#/$defs/TreeNode"}}));
  EXPECT_EQ(schema.at("$defs").at("TreeNode"), node);
  EXPECT_EQ(BuildFieldSchema(FieldAt(tree, "/children"))["$defs"]["TreeNode"], node);
  EXPECT_FALSE(SchemaOf<sample::TableProps>("Table").contains("$defs"));
}

// Two recursive structs of one name in two namespaces: the C++ names under $defs are
// unqualified, so the second is numbered.
namespace first {
struct Node {
  std::vector<Node> children;
  std::vector<Node> links;
};

template <class V>
void Describe(Node& n, V& v) {
  v.field("children", n.children);
  v.field("links", n.links);
}
}  // namespace first

namespace second {
struct Node {
  std::vector<Node> children;
};

template <class V>
void Describe(Node& n, V& v) {
  v.field("children", n.children);
}
}  // namespace second

struct ForestProps {
  std::vector<first::Node> left;
  std::vector<second::Node> right;
};

template <class V>
void Describe(ForestProps& p, V& v) {
  v.field("left", p.left);
  v.field("right", p.right);
}

// Every reference names the definition of its own struct: a struct met twice inside itself
// refers to the one definition twice, and a namesake gets one of its own.
TEST(BuildJsonSchema, NamesTheDefinitionsOfNamesakeStructsApart) {
  const Json schema = SchemaOf<ForestProps>("Forest");
  const Json& left = schema.at("properties").at("left").at("items");
  const Json& right = schema.at("properties").at("right").at("items");
  const Json first_ref = {{"$ref", "#/$defs/Node"}};
  EXPECT_EQ(left.at("properties").at("children").at("items"), first_ref);
  EXPECT_EQ(left.at("properties").at("links").at("items"), first_ref);
  EXPECT_EQ(right.at("properties").at("children").at("items"), Json({{"$ref", "#/$defs/Node_2"}}));
  EXPECT_EQ(schema.at("$defs").at("Node"), left);
  EXPECT_EQ(schema.at("$defs").at("Node_2"), right);
}

TEST(BuildJsonSchema, CarriesPresentationMetadata) {
  const Json settings = SchemaOf<sample::SettingsProps>("Settings")["properties"];
  EXPECT_EQ(settings.at("columns").at("title"), Json("Columns"));
  EXPECT_EQ(settings.at("opacity").at("description"), Json("Alpha byte."));
  EXPECT_EQ(settings.at("id").at("x-dsb-hidden"), Json(true));
  EXPECT_EQ(settings.at("version").at("readOnly"), Json(true));
}

TEST(BuildJsonSchema, ListsEnumeratorNames) {
  const Json tone = SchemaOf<sample::BadgeProps>("Badge")["properties"]["tone"];
  EXPECT_EQ(DumpJson(tone.at("enum")), R"(["Neutral","Info","Success","Warning","Danger"])");
  EXPECT_EQ(tone.at("default"), Json("Info"));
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
  EXPECT_EQ(level.at("default"), Json(0));
  ASSERT_TRUE(level.contains("anyOf")) << level.dump();
  EXPECT_EQ(DumpJson(level.at("anyOf").at(0).at("enum")), R"(["kLow","kHigh"])");
  EXPECT_EQ(level.at("anyOf").at(1), Json::parse(R"({"type":"integer"})"));
}

TEST(BuildJsonSchema, MakesOptionalsNullable) {
  const Json table = SchemaOf<sample::TableProps>("Table")["properties"];
  EXPECT_EQ(DumpJson(table.at("highlight").at("type")), R"(["number","null"])");
  EXPECT_EQ(table.at("highlight").at("maximum"), Json(100.0));
  EXPECT_TRUE(table.at("highlight").at("default").is_null());
  // An enum cannot take the type-array form: null is not one of its names.
  const Json accent = SchemaOf<sample::SettingsProps>("Settings")["properties"]["accent"];
  ASSERT_TRUE(accent.contains("anyOf"));
  EXPECT_EQ(accent.at("anyOf").at(1), Json::parse(R"({"type":"null"})"));
}

TEST(BuildJsonSchema, DescribesListItemsEvenForEmptyLists) {
  sample::TableProps defaults;
  defaults.columns = {};
  const Json schema = BuildJsonSchema(Reflect(defaults), "Table", "");
  const Json items = schema.at("properties").at("columns").at("items");
  EXPECT_EQ(items.at("type"), Json("object"));
  EXPECT_EQ(items.at("properties").at("width").at("maximum"), Json(600.0));
  EXPECT_EQ(items.at("properties").at("title").at("default"),
            Json("Column"));  // a new element's value
  EXPECT_FALSE(schema.contains("description"));
}

TEST(BuildJsonSchema, AcceptsColoursAsArraysOrHexText) {
  const Json accent = SchemaOf<sample::CardProps>("Card")["properties"]["accent"];
  ASSERT_EQ(accent.at("anyOf").size(), 2U);
  EXPECT_EQ(accent.at("anyOf").at(0).at("minItems"), Json(3));
  EXPECT_EQ(accent.at("anyOf").at(1).at("type"), Json("string"));
}

TEST(BuildFieldSchema, DescribesOneField) {
  sample::BadgeProps props;
  const FieldTree tree = Reflect(props);
  const Json text = BuildFieldSchema(FieldAt(tree, "/text"));
  EXPECT_EQ(text.at("type"), Json("string"));
  EXPECT_EQ(text.at("default"), Json("Received"));
  EXPECT_EQ(text.at("x-dsb-cppType"), Json("std::string_view"));
}

}  // namespace
}  // namespace dsb::describe
