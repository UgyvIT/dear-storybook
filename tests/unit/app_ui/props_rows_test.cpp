#include "panels/props_rows.h"

#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"

namespace dsb::app_ui {
namespace {

Json ComponentSchema(const char* component) {
  const dsb::testing::FixtureStorybook stories;
  const services::WorkbenchService service(stories.Get(), nullptr, services::ProjectConfig{});
  Expected<Json> schema = service.Schema(component);
  return schema ? *schema : Json();
}

const PropRow* FindRow(const std::vector<PropRow>& rows, const std::string& name) {
  for (const PropRow& row : rows) {
    if (row.name == name) {
      return &row;
    }
  }
  return nullptr;
}

TEST(BuildPropRows, DescribesEveryPropInDeclarationOrder) {
  const std::vector<PropRow> rows = BuildPropRows(ComponentSchema("display-status-badge"));
  std::vector<std::string> names;
  names.reserve(rows.size());
  for (const PropRow& row : rows) {
    names.push_back(row.name);
  }
  EXPECT_EQ(names, (std::vector<std::string>{"text", "tone", "filled", "maxWidth", "count", "limit",
                                             "ratio", "note", "tooltip"}));
  EXPECT_EQ(rows.front(), (PropRow{.name = "text",
                                   .type = "std::string_view",
                                   .default_value = "\"Received\"",
                                   .doc = "The label; always text, never colour alone."}));
}

TEST(BuildPropRows, WritesConstraintsAsTheMarkdownDocsDo) {
  const std::vector<PropRow> rows = BuildPropRows(ComponentSchema("display-status-badge"));
  const std::vector<std::pair<std::string, std::string>> expected{
      {"tone", "one of: Neutral, Info, Success, Warning, Danger"},
      {"maxWidth", "range 0–400 px"},
      {"count", "range 0–99"},
      {"limit", "min 0"},  // unsigned
      {"ratio", "range 0–1 · step 0.05"},
      {"note", "multiline"},
      {"tooltip", "suggestions: Status of the order, Waiting"},
      {"filled", ""},
  };
  for (const auto& [name, constraints] : expected) {
    const PropRow* row = FindRow(rows, name);
    EXPECT_EQ(row == nullptr ? "<missing>" : row->constraints, constraints) << name;
  }
}

TEST(BuildPropRows, FollowsAStructWithItsMembers) {
  const std::vector<PropRow> rows = BuildPropRows(ComponentSchema("layout-card"));
  ASSERT_EQ(rows.size(), 6U);
  EXPECT_EQ(rows[2].constraints, "range 0–32 px");
  EXPECT_EQ(rows[3].name, "footer");
  EXPECT_EQ(rows[3].default_value, "") << "the members carry the values";
  EXPECT_EQ(rows[4], (PropRow{.name = "footer.primaryLabel",
                              .type = "std::string_view",
                              .default_value = "\"Save\"",
                              .doc = "Main action.",
                              .depth = 1}));
  EXPECT_EQ(rows[5].name, "footer.secondaryLabel");
}

TEST(BuildPropRows, ReadsListsOptionalsAndStringLimits) {
  const Json schema = Json::parse(R"({
    "type": "object",
    "properties": {
      "columns": {"type": "array", "default": [],
                  "items": {"type": "object", "properties": {"title": {"type": "string"}}}},
      "weights": {"type": "array", "items": {"type": "number", "minimum": 0, "maximum": 1}},
      "accent": {"anyOf": [{"type": "string", "enum": ["Info", "Danger"]}, {"type": "null"}],
                 "default": null},
      "footer": {"type": ["object", "null"], "default": {"label": "Save"},
                 "properties": {"label": {"type": "string"}}},
      "code": {"type": "string", "minLength": 2, "maxLength": 12, "readOnly": true,
               "x-dsb-hidden": true},
      "notes": {"type": "string",
                "default": "a very long default value that the table cannot show in full"}
    }
  })");
  const std::vector<PropRow> rows = BuildPropRows(schema);
  ASSERT_EQ(rows.size(), 8U);
  EXPECT_EQ(rows[1].name, "columns[].title");
  EXPECT_EQ(rows[1].depth, 1);
  EXPECT_EQ(rows[2].constraints, "range 0–1");
  EXPECT_EQ(rows[3].constraints, "one of: Info, Danger");
  EXPECT_EQ(rows[3].default_value, "null");
  EXPECT_EQ(rows[4].default_value, "{…}") << "an engaged optional struct";
  EXPECT_EQ(rows[5].name, "footer.label");
  EXPECT_EQ(rows[6].constraints,
            "at least 2 characters · at most 12 characters · read-only · hidden");
  EXPECT_EQ(rows[7].default_value, "\"a very long default value that the table canno…");
}

// A struct that holds a list of itself refers to its own definition inside its schema.
TEST(BuildPropRows, StopsAtAReferenceToADefinition) {
  const Json schema = Json::parse(R"({
    "type": "object",
    "properties": {
      "children": {"type": "array", "items": {"type": "object", "properties": {
        "label": {"type": "string"},
        "children": {"type": "array", "items": {"$ref": "#/$defs/TreeNode"}}}}}
    }
  })");
  std::vector<std::string> names;
  for (const PropRow& row : BuildPropRows(schema)) {
    names.push_back(row.name);
  }
  EXPECT_EQ(names,
            (std::vector<std::string>{"children", "children[].label", "children[].children"}));
}

TEST(BuildPropRows, GivesNoRowsForAnythingButAnObjectSchema) {
  EXPECT_TRUE(BuildPropRows(Json()).empty());
  EXPECT_TRUE(BuildPropRows(Json::parse(R"({"type": "object"})")).empty());
  EXPECT_TRUE(BuildPropRows(Json::parse(R"({"properties": []})")).empty());
}

}  // namespace
}  // namespace dsb::app_ui
