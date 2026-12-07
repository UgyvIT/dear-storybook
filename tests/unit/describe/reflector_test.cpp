#include "dsb/describe/reflector.h"

#include <cstdint>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "support/field_at.h"
#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using dsb::testing::FieldAt;
using sample::BadgeProps;
using sample::Tone;

TEST(Reflect, ProducesOneFieldPerDescribedMemberInOrder) {
  BadgeProps props;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(tree.type_name, "sample::BadgeProps");
  ASSERT_EQ(tree.fields.size(), 9U);
  EXPECT_EQ(tree.fields[0].name, "text");
  EXPECT_EQ(tree.fields[3].name, "maxWidth");
  EXPECT_EQ(tree.fields[8].name, "tooltip");
}

TEST(Reflect, ClassifiesScalarKindsAndTypes) {
  BadgeProps props;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(FieldAt(tree, "/text").kind, FieldKind::kString);
  EXPECT_EQ(FieldAt(tree, "/text").cpp_type, "std::string_view");
  EXPECT_EQ(FieldAt(tree, "/tone").kind, FieldKind::kEnum);
  EXPECT_EQ(FieldAt(tree, "/tone").cpp_type, "Tone");
  EXPECT_EQ(FieldAt(tree, "/filled").kind, FieldKind::kBool);
  EXPECT_EQ(FieldAt(tree, "/maxWidth").kind, FieldKind::kFloat);
  EXPECT_EQ(FieldAt(tree, "/maxWidth").cpp_type, "float");
  EXPECT_EQ(FieldAt(tree, "/count").kind, FieldKind::kInt);
  EXPECT_EQ(FieldAt(tree, "/limit").kind, FieldKind::kUInt);
  EXPECT_EQ(FieldAt(tree, "/ratio").kind, FieldKind::kFloat);
  EXPECT_EQ(FieldAt(tree, "/note").cpp_type, "std::string");
  EXPECT_EQ(FieldAt(tree, "/tooltip").cpp_type, "const char*");
}

TEST(Reflect, CarriesMetadataFromTheDescribeChain) {
  BadgeProps props;
  const FieldTree tree = Reflect(props);
  const Field& width = FieldAt(tree, "/maxWidth");
  EXPECT_EQ(width.meta.min, 0.0);
  EXPECT_EQ(width.meta.max, 400.0);
  EXPECT_EQ(width.meta.unit, "px");
  EXPECT_EQ(width.meta.doc, "0 = no limit.");
  EXPECT_TRUE(FieldAt(tree, "/note").meta.multiline);
  EXPECT_EQ(FieldAt(tree, "/ratio").meta.step, 0.05);
  EXPECT_EQ(FieldAt(tree, "/tooltip").meta.options.size(), 2U);
}

TEST(Reflect, LinksEnumFieldsToTheirEnumInfo) {
  BadgeProps props;
  const FieldTree tree = Reflect(props);
  const Field& tone = FieldAt(tree, "/tone");
  ASSERT_NE(tone.enum_info, nullptr);
  EXPECT_EQ(tone.enum_info->entries.size(), 5U);
}

TEST(FieldGet, ReadsLiveValuesInTheirCanonicalForm) {
  BadgeProps props;
  props.count = -4;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(std::get<std::string>(FieldAt(tree, "/text").Get()), "Received");
  EXPECT_EQ(std::get<std::int64_t>(FieldAt(tree, "/tone").Get()), 1);
  EXPECT_EQ(std::get<bool>(FieldAt(tree, "/filled").Get()), true);
  EXPECT_EQ(std::get<double>(FieldAt(tree, "/maxWidth").Get()), 0.0);
  EXPECT_EQ(std::get<std::int64_t>(FieldAt(tree, "/count").Get()), -4);
  EXPECT_EQ(std::get<std::uint64_t>(FieldAt(tree, "/limit").Get()), 10U);
  EXPECT_EQ(std::get<std::string>(FieldAt(tree, "/tooltip").Get()), "Status of the order");
}

TEST(FieldGet, ReadsFloatsAsTheShortestDecimal) {
  BadgeProps props;
  props.maxWidth = 0.42F;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(std::get<double>(FieldAt(tree, "/maxWidth").Get()), 0.42);
}

TEST(FieldGet, TreatsNullCStringsAsEmpty) {
  BadgeProps props;
  props.tooltip = nullptr;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(std::get<std::string>(FieldAt(tree, "/tooltip").Get()), "");
}

TEST(FieldSet, WritesThroughToTheLiveProps) {
  BadgeProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props);
  ASSERT_TRUE(FieldAt(tree, "/tone").Set(std::int64_t{3}, buffers));
  ASSERT_TRUE(FieldAt(tree, "/filled").Set(false, buffers));
  ASSERT_TRUE(FieldAt(tree, "/maxWidth").Set(140.0, buffers));
  ASSERT_TRUE(FieldAt(tree, "/limit").Set(std::uint64_t{42}, buffers));
  ASSERT_TRUE(FieldAt(tree, "/note").Set(std::string("changed"), buffers));
  EXPECT_EQ(props.tone, Tone::Warning);
  EXPECT_FALSE(props.filled);
  EXPECT_FLOAT_EQ(props.maxWidth, 140.0F);
  EXPECT_EQ(props.limit, 42U);
  EXPECT_EQ(props.note, "changed");
}

TEST(FieldSet, StoresViewTypedStringsInTheBuffers) {
  BadgeProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props);
  {
    std::string temporary = "Waiting for a truck";
    ASSERT_TRUE(FieldAt(tree, "/text").Set(temporary, buffers));
    ASSERT_TRUE(FieldAt(tree, "/tooltip").Set(temporary + "!", buffers));
  }  // the source strings are gone; the props must still be valid
  EXPECT_EQ(props.text, "Waiting for a truck");
  EXPECT_STREQ(props.tooltip, "Waiting for a truck!");
  EXPECT_EQ(buffers.StringCount(), 2U);
}

TEST(FieldSet, RejectsTheWrongAlternativeWithThePath) {
  BadgeProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props);
  const Expected<void> result = FieldAt(tree, "/filled").Set(std::string("yes"), buffers);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message, "Expected a bool value for 'filled'");
  EXPECT_EQ(result.error().context, "/filled");
  EXPECT_FALSE(FieldAt(tree, "/limit").Set(std::int64_t{1}, buffers));  // unsigned wants uint64
}

TEST(FieldSet, RejectsIntegersThatDoNotFit) {
  BadgeProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props);
  const Expected<void> result =
      FieldAt(tree, "/count").Set(std::int64_t{1'099'511'627'776}, buffers);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message, "1099511627776 is out of range for 'count' (int)");
  EXPECT_EQ(props.count, 3);
}

}  // namespace
}  // namespace dsb::describe
