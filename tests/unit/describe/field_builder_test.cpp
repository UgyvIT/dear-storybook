#include "dsb/describe/field_builder.h"

#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace dsb::describe {
namespace {

Field MakeField(std::string name, FieldKind kind) {
  Field field;
  field.path = "/" + name;
  field.name = std::move(name);
  field.kind = kind;
  return field;
}

TEST(FieldBuilder, ChainsMetadataOntoTheField) {
  std::vector<Field> fields{MakeField("maxWidth", FieldKind::kFloat)};
  FieldBuilder(fields, 0).range(0, 400).step(10).unit("px").doc("0 = no limit.").label("Max width");

  const FieldMeta& meta = fields[0].meta;
  EXPECT_EQ(meta.min, 0.0);
  EXPECT_EQ(meta.max, 400.0);
  EXPECT_EQ(meta.step, 10.0);
  EXPECT_EQ(meta.unit, "px");
  EXPECT_EQ(meta.doc, "0 = no limit.");
  EXPECT_EQ(meta.label, "Max width");
  EXPECT_EQ(fields[0].DisplayLabel(), "Max width");
}

TEST(FieldBuilder, SetsFlagsAndOptions) {
  std::vector<Field> fields{MakeField("text", FieldKind::kString)};
  FieldBuilder(fields, 0).multiline().hidden().readonly().options({"Received", "Shipped"});

  const FieldMeta& meta = fields[0].meta;
  EXPECT_TRUE(meta.multiline);
  EXPECT_TRUE(meta.hidden);
  EXPECT_TRUE(meta.read_only);
  EXPECT_EQ(meta.options, (std::vector<std::string>{"Received", "Shipped"}));
}

TEST(FieldBuilder, FlagsCanBeTurnedOffExplicitly) {
  std::vector<Field> fields{MakeField("text", FieldKind::kString)};
  FieldBuilder(fields, 0).hidden().hidden(false);
  EXPECT_FALSE(fields[0].meta.hidden);
}

TEST(FieldBuilder, ValueConstraintsReachListAndOptionalElements) {
  Field list = MakeField("weights", FieldKind::kList);
  list.children = {MakeField("0", FieldKind::kFloat), MakeField("1", FieldKind::kFloat)};
  Field group_element = MakeField("2", FieldKind::kGroup);
  group_element.children = {MakeField("title", FieldKind::kString)};
  list.children.push_back(group_element);
  std::vector<Field> fields{list};

  FieldBuilder(fields, 0).range(0, 1).unit("%").doc("Weights.");

  EXPECT_EQ(fields[0].meta.max, 1.0);
  EXPECT_EQ(fields[0].children[0].meta.max, 1.0);
  EXPECT_EQ(fields[0].children[1].meta.unit, "%");
  // Presentation stays on the list itself; groups keep their own metadata.
  EXPECT_TRUE(fields[0].children[0].meta.doc.empty());
  EXPECT_FALSE(fields[0].children[2].meta.max.has_value());
  EXPECT_FALSE(fields[0].children[2].children[0].meta.max.has_value());
}

TEST(FieldBuilder, ReadOnlyCoversEveryDescendantIncludingGroupMembers) {
  Field list = MakeField("columns", FieldKind::kList);
  Field element = MakeField("0", FieldKind::kGroup);
  element.children = {MakeField("title", FieldKind::kString)};
  list.children = {element};
  std::vector<Field> fields{list};

  FieldBuilder(fields, 0).readonly();

  EXPECT_TRUE(fields[0].meta.read_only);
  EXPECT_TRUE(fields[0].children[0].meta.read_only);
  EXPECT_TRUE(fields[0].children[0].children[0].meta.read_only);
}

TEST(FieldBuilder, AddressesFieldsByIndexSoLaterInsertionsAreSafe) {
  std::vector<Field> fields{MakeField("a", FieldKind::kBool)};
  FieldBuilder builder(fields, 0);
  fields.reserve(64);  // reallocation must not invalidate the builder
  fields.push_back(MakeField("b", FieldKind::kBool));
  builder.doc("first");
  EXPECT_EQ(fields[0].meta.doc, "first");
  EXPECT_TRUE(fields[1].meta.doc.empty());
}

}  // namespace
}  // namespace dsb::describe
