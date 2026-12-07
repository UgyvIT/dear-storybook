#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "dsb/describe/reflector.h"

#include "support/field_at.h"
#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using dsb::testing::FieldAt;
using sample::TableProps;

TEST(ReflectOptional, EngagedOptionalHasItsValueAsTheOnlyChild) {
  TableProps props;
  const FieldTree tree = Reflect(props);
  const Field& footer = FieldAt(tree, "/footer");
  EXPECT_EQ(footer.kind, FieldKind::kOptional);
  ASSERT_EQ(footer.children.size(), 1U);
  EXPECT_EQ(footer.children[0].kind, FieldKind::kGroup);
  EXPECT_EQ(footer.children[0].path, "/footer");
  EXPECT_EQ(footer.children[0].children[0].path, "/footer/primaryLabel");
}

TEST(ReflectOptional, EmptyOptionalHasNoChildren) {
  TableProps props;
  const FieldTree tree = Reflect(props);
  const Field& highlight = FieldAt(tree, "/highlight");
  EXPECT_TRUE(highlight.children.empty());
  EXPECT_FALSE(highlight.ops->is_engaged(highlight));
  EXPECT_EQ(highlight.meta.unit, "%");
}

TEST(ReflectOptional, EngagingAndResettingChangesTheMember) {
  TableProps props;
  const FieldTree tree = Reflect(props);
  const Field& highlight = FieldAt(tree, "/highlight");
  highlight.ops->set_engaged(highlight, true);
  EXPECT_EQ(props.highlight, std::optional<float>(0.0F));

  const FieldTree again = Reflect(props);
  const Field& engaged = FieldAt(again, "/highlight");
  ASSERT_EQ(engaged.children.size(), 1U);
  EXPECT_EQ(engaged.children[0].meta.max, 100.0);  // constraints reach the value

  engaged.ops->set_engaged(engaged, false);
  EXPECT_FALSE(props.highlight.has_value());
}

TEST(ReflectContainers, SpellsContainerTypesReadably) {
  TableProps props;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(FieldAt(tree, "/columns").cpp_type, "std::span<const Column>");
  EXPECT_EQ(FieldAt(tree, "/tags").cpp_type, "std::span<const std::string_view>");
  EXPECT_EQ(FieldAt(tree, "/weights").cpp_type, "std::vector<float>");
  EXPECT_EQ(FieldAt(tree, "/rows").cpp_type, "std::vector<std::string>");
  EXPECT_EQ(FieldAt(tree, "/highlight").cpp_type, "std::optional<float>");
  EXPECT_EQ(FieldAt(tree, "/footer").cpp_type, "std::optional<CardFooter>");
}

TEST(ReflectList, ReflectsVectorElementsWithIndexPaths) {
  TableProps props;
  const FieldTree tree = Reflect(props);
  const Field& weights = FieldAt(tree, "/weights");
  EXPECT_EQ(weights.kind, FieldKind::kList);
  ASSERT_EQ(weights.children.size(), 2U);
  EXPECT_EQ(weights.children[1].name, "1");
  EXPECT_EQ(weights.children[1].path, "/weights/1");
  EXPECT_EQ(weights.children[1].meta.max, 1.0);
  EXPECT_EQ(std::get<double>(weights.children[1].Get()), 0.75);
}

TEST(ReflectList, ResizesVectorsInPlace) {
  TableProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props, buffers);
  const Field& rows = FieldAt(tree, "/rows");
  EXPECT_EQ(rows.ops->size(rows), 2U);
  rows.ops->resize(rows, 3, buffers);
  ASSERT_EQ(props.rows.size(), 3U);
  EXPECT_EQ(props.rows[2], "");
}

TEST(ReflectList, SpanElementsAreReadOnlyWithoutBuffers) {
  TableProps props;
  const FieldTree tree = Reflect(props);
  const Field& columns = FieldAt(tree, "/columns");
  ASSERT_EQ(columns.children.size(), 2U);
  EXPECT_TRUE(columns.children[0].meta.read_only);
  EXPECT_TRUE(columns.children[0].children[0].meta.read_only);
  EXPECT_EQ(props.columns.data(), sample::kDefaultColumns.data());  // untouched
}

TEST(ReflectList, SpansAreMaterializedIntoOwnedStorageWithBuffers) {
  TableProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props, buffers);
  EXPECT_NE(props.columns.data(), sample::kDefaultColumns.data());
  ASSERT_EQ(props.columns.size(), 2U);
  EXPECT_EQ(props.columns[0].title, "Order");

  const Field& title = FieldAt(tree, "/columns/1/title");
  EXPECT_FALSE(title.meta.read_only);
  ASSERT_TRUE(title.Set(std::string("State"), buffers));
  EXPECT_EQ(props.columns[1].title, "State");
  EXPECT_EQ(sample::kDefaultColumns[1].title, "Status");  // the static default is unchanged
}

TEST(ReflectList, ReflectingAgainKeepsTheMaterializedStorage) {
  TableProps props;
  ArgBuffers buffers;
  (void)Reflect(props, buffers);
  const auto* first = props.columns.data();
  (void)Reflect(props, buffers);
  EXPECT_EQ(props.columns.data(), first);
}

TEST(ReflectList, ResizesSpansThroughOwnedStorage) {
  TableProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props, buffers);
  const Field& tags = FieldAt(tree, "/tags");
  tags.ops->resize(tags, 3, buffers);
  ASSERT_EQ(props.tags.size(), 3U);
  EXPECT_EQ(props.tags[0], "urgent");
  EXPECT_EQ(props.tags[2], "");
}

// A span of mutable elements views the story's own array just as a span of const ones does: an
// edit used to write into that array, so "reset" could not undo it and every later session of
// the story saw it.
struct Levels {
  std::span<int> values;
};

template <class V>
void Describe(Levels& p, V& v) {
  v.field("values", p.values);
}

TEST(ReflectList, CopiesASpanOfMutableElementsBeforeEditingIt) {
  std::array<int, 2> story_array{3, 4};
  Levels props{.values = story_array};
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props, buffers);
  ASSERT_TRUE(FieldAt(tree, "/values/0").Set(std::int64_t{9}, buffers));
  EXPECT_EQ(props.values[0], 9);
  EXPECT_EQ(story_array[0], 3);

  Levels viewed{.values = story_array};
  const FieldTree read_only = Reflect(viewed);
  EXPECT_TRUE(FieldAt(read_only, "/values/0").meta.read_only);
  EXPECT_EQ(viewed.values.data(), story_array.data());
}

TEST(ElementPrototype, DescribesTheElementTypeOfEmptyContainers) {
  TableProps props;
  props.weights.clear();
  props.footer.reset();
  const FieldTree tree = Reflect(props);
  const Field weight = ElementPrototypeOf(FieldAt(tree, "/weights"));
  EXPECT_EQ(weight.kind, FieldKind::kFloat);
  EXPECT_EQ(weight.meta.max, 1.0);  // the list's constraints apply to new elements
  const Field footer = ElementPrototypeOf(FieldAt(tree, "/footer"));
  EXPECT_EQ(footer.kind, FieldKind::kGroup);
  ASSERT_EQ(footer.children.size(), 2U);
  EXPECT_EQ(std::get<std::string>(footer.children[0].Get()), "Save");
}

TEST(ElementPrototype, DescribesTheTypeRatherThanTheInstance) {
  TableProps props;
  FieldTree tree = Reflect(props);
  Field& columns = FieldAt(tree, "/columns");
  columns.meta.read_only = true;
  EXPECT_FALSE(ElementPrototypeOf(columns).meta.read_only);
  EXPECT_EQ(std::get<std::string>(ElementPrototypeOf(columns).children[0].Get()), "Column");
}

TEST(RefreshChildren, RebuildsElementsAfterAResizeWithConstraints) {
  TableProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  Field& weights = FieldAt(tree, "/weights");
  weights.ops->resize(weights, 4, buffers);
  weights.ops->refresh_children(weights, &buffers);
  ASSERT_EQ(weights.children.size(), 4U);
  EXPECT_EQ(weights.children[3].path, "/weights/3");
  EXPECT_EQ(weights.children[3].meta.max, 1.0);
}

TEST(RefreshChildren, FollowsAnOptionalBeingEngaged) {
  TableProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  Field& highlight = FieldAt(tree, "/highlight");
  highlight.ops->set_engaged(highlight, true);
  highlight.ops->refresh_children(highlight, &buffers);
  ASSERT_EQ(highlight.children.size(), 1U);
  EXPECT_EQ(highlight.children[0].meta.unit, "%");
}

}  // namespace
}  // namespace dsb::describe
