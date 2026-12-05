#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "dsb/describe/reflector.h"

#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using sample::CardProps;

TEST(ReflectComposite, ClassifiesColoursVectorsAndGroups) {
  CardProps props;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(tree.Find("/accent")->kind, FieldKind::kColor);
  EXPECT_EQ(tree.Find("/accent")->cpp_type, "Color");
  EXPECT_EQ(tree.Find("/padding")->kind, FieldKind::kVec2);
  EXPECT_EQ(tree.Find("/footer")->kind, FieldKind::kGroup);
  EXPECT_EQ(tree.Find("/footer")->cpp_type, "CardFooter");
}

TEST(ReflectComposite, ReflectsGroupMembersAsChildrenWithNestedPaths) {
  CardProps props;
  const FieldTree tree = Reflect(props);
  const Field& footer = *tree.Find("/footer");
  ASSERT_EQ(footer.children.size(), 2U);
  EXPECT_EQ(footer.children[0].path, "/footer/primaryLabel");
  EXPECT_EQ(footer.children[0].meta.doc, "Main action.");
  EXPECT_EQ(footer.meta.doc, "Action buttons.");
}

TEST(ReflectComposite, ReadsAndWritesColours) {
  CardProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props);
  const Field& accent = *tree.Find("/accent");
  EXPECT_EQ(std::get<Color4>(accent.Get()), (Color4{0.42F, 0.55F, 1.0F, 1.0F}));
  ASSERT_TRUE(accent.Set(Color4{1.0F, 0.0F, 0.0F, 0.5F}, buffers));
  EXPECT_FLOAT_EQ(props.accent.x, 1.0F);
  EXPECT_FLOAT_EQ(props.accent.w, 0.5F);
}

TEST(ReflectComposite, ReadsAndWritesVectors) {
  CardProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props);
  const Field& padding = *tree.Find("/padding");
  EXPECT_EQ(std::get<Vec2>(padding.Get()), (Vec2{12.0F, 8.0F}));
  ASSERT_TRUE(padding.Set(Vec2{4.0F, 2.0F}, buffers));
  EXPECT_FLOAT_EQ(props.padding.y, 2.0F);
  EXPECT_FALSE(padding.Set(Color4{}, buffers));
}

TEST(ReflectComposite, WritesGroupMembersThroughTheirOwnFields) {
  CardProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props);
  ASSERT_TRUE(tree.Find("/footer/primaryLabel")->Set(std::string("Publish"), buffers));
  EXPECT_EQ(props.footer.primaryLabel, "Publish");
}

TEST(ReflectComposite, GroupsKnowTheirTypesDefaults) {
  CardProps props;
  props.footer.primaryLabel = "Publish";
  const FieldTree tree = Reflect(props);
  const Field& prototype = tree.Find("/footer")->ops->type_prototype();
  EXPECT_EQ(prototype.kind, FieldKind::kGroup);
  ASSERT_EQ(prototype.children.size(), 2U);
  EXPECT_EQ(std::get<std::string>(prototype.children[0].Get()), "Save");
}

TEST(ReflectComposite, GroupsHaveNoScalarValue) {
  CardProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props);
  const Field& footer = *tree.Find("/footer");
  EXPECT_TRUE(std::holds_alternative<std::monostate>(footer.Get()));
  const Expected<void> result = footer.Set(std::string("x"), buffers);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message, "'footer' is a group field; set its members instead");
}

}  // namespace
}  // namespace dsb::describe
