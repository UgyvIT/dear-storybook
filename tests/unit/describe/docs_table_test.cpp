#include "dsb/describe/docs_table.h"

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/utf8.h"
#include "dsb/describe/reflector.h"

#include "support/found.h"
#include "support/sample_components.h"

namespace dsb::describe {
namespace {

template <class Props>
std::vector<DocsRow> RowsOf(Props props = {}) {
  return BuildDocsRows(Reflect(props));
}

const DocsRow& RowAt(const std::vector<DocsRow>& rows, std::string_view path) {
  const auto row = std::ranges::find(rows, path, &DocsRow::path);
  return dsb::testing::Found(row == rows.end() ? nullptr : &*row, "docs row " + std::string(path));
}

TEST(BuildDocsRows, HasOneRowPerScalarFieldInDeclarationOrder) {
  const std::vector<DocsRow> rows = RowsOf<sample::BadgeProps>();
  ASSERT_EQ(rows.size(), 9U);
  EXPECT_EQ(rows[0].name, "text");
  EXPECT_EQ(rows[0].type, "std::string_view");
  EXPECT_EQ(rows[0].default_value, "\"Received\"");
  EXPECT_EQ(rows[0].doc, "The label; always text, never colour alone.");
  EXPECT_EQ(rows[0].depth, 0);
  EXPECT_EQ(rows[8].name, "tooltip");
}

TEST(BuildDocsRows, DescribesConstraintsInWords) {
  const std::vector<DocsRow> rows = RowsOf<sample::BadgeProps>();
  EXPECT_EQ(RowAt(rows, "/maxWidth").constraints, "range 0–400 px");
  EXPECT_EQ(RowAt(rows, "/ratio").constraints, "range 0–1 · step 0.05");
  EXPECT_EQ(RowAt(rows, "/tone").constraints, "one of: Neutral, Info, Success, Warning, Danger");
  EXPECT_EQ(RowAt(rows, "/tooltip").constraints, "suggestions: Status of the order, Waiting");
  EXPECT_EQ(RowAt(rows, "/note").constraints, "multiline");
  // The bounds of the schema, which the Docs panel words: an unsigned type starts at 0, and a
  // type narrower than int ends at its limits.
  EXPECT_EQ(RowAt(rows, "/limit").constraints, "min 0");
  EXPECT_EQ(RowAt(RowsOf<sample::SettingsProps>(), "/opacity").constraints, "range 0–255");
}

// The members of a struct that holds a list of itself used to be listed without end.
TEST(BuildDocsRows, ListsTheMembersOfARecursiveStructOnce) {
  std::vector<std::string> paths;
  for (const DocsRow& row : RowsOf<sample::TreeNode>()) {
    paths.push_back(row.path);
  }
  EXPECT_EQ(paths, (std::vector<std::string>{"/label", "/children", "/children/-/label",
                                             "/children/-/children"}));
}

TEST(BuildDocsRows, ShowsLabelsAndPresentationFlags) {
  const std::vector<DocsRow> rows = RowsOf<sample::SettingsProps>();
  EXPECT_EQ(RowAt(rows, "/columns").name, "Columns");
  EXPECT_EQ(RowAt(rows, "/id").constraints, "hidden");
  EXPECT_EQ(RowAt(rows, "/version").constraints, "read-only");
}

TEST(BuildDocsRows, NestsStructMembersBelowTheirStruct) {
  const std::vector<DocsRow> rows = RowsOf<sample::CardProps>();
  ASSERT_EQ(rows.size(), 6U);
  EXPECT_EQ(rows[3].path, "/footer");
  EXPECT_EQ(rows[3].default_value, "");  // the members carry the values
  EXPECT_EQ(rows[4].path, "/footer/primaryLabel");
  EXPECT_EQ(rows[4].depth, 1);
  EXPECT_EQ(rows[4].default_value, "\"Save\"");
}

TEST(BuildDocsRows, ShowsTheMembersOfListElementsWithNewElementDefaults) {
  const std::vector<DocsRow> rows = RowsOf<sample::TableProps>();
  const DocsRow& columns = RowAt(rows, "/columns");
  EXPECT_EQ(columns.type, "std::span<const Column>");
  const DocsRow& title = RowAt(rows, "/columns/-/title");
  EXPECT_EQ(title.depth, 1);
  EXPECT_EQ(title.default_value, "\"Column\"");
  EXPECT_EQ(RowAt(rows, "/columns/-/width").constraints, "range 0–600 px");
}

TEST(BuildDocsRows, ShowsOptionalStructMembersEngagedOrNot) {
  const std::vector<DocsRow> engaged = RowsOf<sample::TableProps>();
  EXPECT_EQ(RowAt(engaged, "/footer").default_value, "{…}");
  EXPECT_EQ(RowAt(engaged, "/footer/primaryLabel").depth, 1);

  sample::TableProps empty;
  empty.footer.reset();
  const std::vector<DocsRow> disengaged = RowsOf(empty);
  EXPECT_EQ(RowAt(disengaged, "/footer").default_value, "null");
  EXPECT_EQ(RowAt(disengaged, "/footer/secondaryLabel").default_value, "\"Cancel\"");
}

TEST(BuildDocsRows, ShowsListDefaultsAsCompactJson) {
  const std::vector<DocsRow> rows = RowsOf<sample::TableProps>();
  EXPECT_EQ(RowAt(rows, "/weights").default_value, "[0.25,0.75]");
  EXPECT_EQ(RowAt(rows, "/highlight").default_value, "null");
}

TEST(BuildDocsRows, ShortensLongDefaultsAtCodePointBoundaries) {
  sample::BadgeProps props;
  props.text = "Árvíztűrő tükörfúrógép – a very long default label that keeps going";
  const std::string value = RowsOf(props)[0].default_value;
  EXPECT_TRUE(value.ends_with("…"));
  EXPECT_EQ(utf8::CountCodePoints(value), 48U);
  EXPECT_TRUE(utf8::IsValid(value));
}

}  // namespace
}  // namespace dsb::describe
