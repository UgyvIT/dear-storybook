#include "dsb/describe/field.h"

#include <string>
#include <utility>

#include <gtest/gtest.h>

namespace dsb::describe {
namespace {

Field MakeField(std::string name, std::string path, FieldKind kind) {
  Field field;
  field.name = std::move(name);
  field.path = std::move(path);
  field.kind = kind;
  return field;
}

FieldTree SampleTree() {
  Field footer = MakeField("footer", "/footer", FieldKind::kGroup);
  footer.children = {MakeField("primaryLabel", "/footer/primaryLabel", FieldKind::kString)};
  Field columns = MakeField("columns", "/columns", FieldKind::kList);
  Field column = MakeField("0", "/columns/0", FieldKind::kGroup);
  column.children = {MakeField("title", "/columns/0/title", FieldKind::kString)};
  columns.children = {column};
  FieldTree tree;
  tree.fields = {MakeField("text", "/text", FieldKind::kString),
                 MakeField("textSize", "/textSize", FieldKind::kFloat), footer, columns};
  return tree;
}

TEST(FieldTree, FindsTopLevelAndNestedFieldsByJsonPointer) {
  const FieldTree tree = SampleTree();
  ASSERT_NE(tree.Find("/text"), nullptr);
  EXPECT_EQ(tree.Find("/text")->name, "text");
  ASSERT_NE(tree.Find("/footer/primaryLabel"), nullptr);
  EXPECT_EQ(tree.Find("/footer/primaryLabel")->name, "primaryLabel");
  ASSERT_NE(tree.Find("/columns/0/title"), nullptr);
}

TEST(FieldTree, DoesNotConfusePrefixesOfNames) {
  const FieldTree tree = SampleTree();
  ASSERT_NE(tree.Find("/textSize"), nullptr);
  EXPECT_EQ(tree.Find("/textSize")->name, "textSize");
  EXPECT_EQ(tree.Find("/tex"), nullptr);
  EXPECT_EQ(tree.Find("/text/size"), nullptr);
  EXPECT_EQ(tree.Find("/missing"), nullptr);
}

TEST(FieldTree, MutableFindAllowsEditingMetadata) {
  FieldTree tree = SampleTree();
  Field* field = tree.Find("/footer/primaryLabel");
  ASSERT_NE(field, nullptr);
  field->meta.doc = "Main action";
  EXPECT_EQ(tree.Find("/footer/primaryLabel")->meta.doc, "Main action");
}

TEST(PropagateValueConstraints, CopiesValueConstraintsToScalarElements) {
  Field list = MakeField("weights", "/weights", FieldKind::kList);
  list.meta.min = 0.0;
  list.meta.max = 1.0;
  list.meta.unit = "%";
  list.meta.doc = "Weights.";
  list.children = {MakeField("0", "/weights/0", FieldKind::kFloat)};

  PropagateValueConstraints(list);

  EXPECT_EQ(list.children[0].meta.max, 1.0);
  EXPECT_EQ(list.children[0].meta.unit, "%");
  EXPECT_TRUE(list.children[0].meta.doc.empty());
}

TEST(PropagateValueConstraints, LeavesGroupMembersAloneUnlessReadOnly) {
  Field list = MakeField("columns", "/columns", FieldKind::kList);
  list.meta.max = 5.0;
  Field element = MakeField("0", "/columns/0", FieldKind::kGroup);
  element.children = {MakeField("title", "/columns/0/title", FieldKind::kString)};
  list.children = {element};

  PropagateValueConstraints(list);
  EXPECT_FALSE(list.children[0].children[0].meta.max.has_value());
  EXPECT_FALSE(list.children[0].children[0].meta.read_only);

  list.meta.read_only = true;
  PropagateValueConstraints(list);
  EXPECT_TRUE(list.children[0].children[0].meta.read_only);
}

TEST(PropagateValueConstraints, IgnoresScalarAndGroupFields) {
  Field group = MakeField("footer", "/footer", FieldKind::kGroup);
  group.meta.max = 3.0;
  group.children = {MakeField("size", "/footer/size", FieldKind::kFloat)};
  PropagateValueConstraints(group);
  EXPECT_FALSE(group.children[0].meta.max.has_value());
}

TEST(FieldKindName, NamesEveryKind) {
  EXPECT_EQ(FieldKindName(FieldKind::kBool), "bool");
  EXPECT_EQ(FieldKindName(FieldKind::kInt), "int");
  EXPECT_EQ(FieldKindName(FieldKind::kUInt), "uint");
  EXPECT_EQ(FieldKindName(FieldKind::kFloat), "float");
  EXPECT_EQ(FieldKindName(FieldKind::kEnum), "enum");
  EXPECT_EQ(FieldKindName(FieldKind::kString), "string");
  EXPECT_EQ(FieldKindName(FieldKind::kColor), "color");
  EXPECT_EQ(FieldKindName(FieldKind::kVec2), "vec2");
  EXPECT_EQ(FieldKindName(FieldKind::kGroup), "group");
  EXPECT_EQ(FieldKindName(FieldKind::kOptional), "optional");
  EXPECT_EQ(FieldKindName(FieldKind::kList), "list");
}

TEST(IsScalarKind, ExcludesContainers) {
  EXPECT_TRUE(IsScalarKind(FieldKind::kEnum));
  EXPECT_TRUE(IsScalarKind(FieldKind::kColor));
  EXPECT_FALSE(IsScalarKind(FieldKind::kGroup));
  EXPECT_FALSE(IsScalarKind(FieldKind::kOptional));
  EXPECT_FALSE(IsScalarKind(FieldKind::kList));
}

}  // namespace
}  // namespace dsb::describe
