#include "dsb/describe/reflector.h"

#include <cstdint>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "support/sample_components.h"

namespace dsb::describe {
namespace {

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
  EXPECT_EQ(tree.Find("/text")->kind, FieldKind::kString);
  EXPECT_EQ(tree.Find("/text")->cpp_type, "std::string_view");
  EXPECT_EQ(tree.Find("/tone")->kind, FieldKind::kEnum);
  EXPECT_EQ(tree.Find("/tone")->cpp_type, "Tone");
  EXPECT_EQ(tree.Find("/filled")->kind, FieldKind::kBool);
  EXPECT_EQ(tree.Find("/maxWidth")->kind, FieldKind::kFloat);
  EXPECT_EQ(tree.Find("/maxWidth")->cpp_type, "float");
  EXPECT_EQ(tree.Find("/count")->kind, FieldKind::kInt);
  EXPECT_EQ(tree.Find("/limit")->kind, FieldKind::kUInt);
  EXPECT_EQ(tree.Find("/ratio")->kind, FieldKind::kFloat);
  EXPECT_EQ(tree.Find("/note")->cpp_type, "std::string");
  EXPECT_EQ(tree.Find("/tooltip")->cpp_type, "const char*");
}

TEST(Reflect, CarriesMetadataFromTheDescribeChain) {
  BadgeProps props;
  const FieldTree tree = Reflect(props);
  const Field& width = *tree.Find("/maxWidth");
  EXPECT_EQ(width.meta.min, 0.0);
  EXPECT_EQ(width.meta.max, 400.0);
  EXPECT_EQ(width.meta.unit, "px");
  EXPECT_EQ(width.meta.doc, "0 = no limit.");
  EXPECT_TRUE(tree.Find("/note")->meta.multiline);
  EXPECT_EQ(tree.Find("/ratio")->meta.step, 0.05);
  EXPECT_EQ(tree.Find("/tooltip")->meta.options.size(), 2U);
}

TEST(Reflect, LinksEnumFieldsToTheirEnumInfo) {
  BadgeProps props;
  const FieldTree tree = Reflect(props);
  const Field& tone = *tree.Find("/tone");
  ASSERT_NE(tone.enum_info, nullptr);
  EXPECT_EQ(tone.enum_info->entries.size(), 5U);
}

TEST(FieldGet, ReadsLiveValuesInTheirCanonicalForm) {
  BadgeProps props;
  props.count = -4;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(std::get<std::string>(tree.Find("/text")->Get()), "Received");
  EXPECT_EQ(std::get<std::int64_t>(tree.Find("/tone")->Get()), 1);
  EXPECT_EQ(std::get<bool>(tree.Find("/filled")->Get()), true);
  EXPECT_EQ(std::get<double>(tree.Find("/maxWidth")->Get()), 0.0);
  EXPECT_EQ(std::get<std::int64_t>(tree.Find("/count")->Get()), -4);
  EXPECT_EQ(std::get<std::uint64_t>(tree.Find("/limit")->Get()), 10U);
  EXPECT_EQ(std::get<std::string>(tree.Find("/tooltip")->Get()), "Status of the order");
}

TEST(FieldGet, ReadsFloatsAsTheShortestDecimal) {
  BadgeProps props;
  props.maxWidth = 0.42F;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(std::get<double>(tree.Find("/maxWidth")->Get()), 0.42);
}

TEST(FieldGet, TreatsNullCStringsAsEmpty) {
  BadgeProps props;
  props.tooltip = nullptr;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(std::get<std::string>(tree.Find("/tooltip")->Get()), "");
}

TEST(FieldSet, WritesThroughToTheLiveProps) {
  BadgeProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props);
  ASSERT_TRUE(tree.Find("/tone")->Set(std::int64_t{3}, buffers));
  ASSERT_TRUE(tree.Find("/filled")->Set(false, buffers));
  ASSERT_TRUE(tree.Find("/maxWidth")->Set(140.0, buffers));
  ASSERT_TRUE(tree.Find("/limit")->Set(std::uint64_t{42}, buffers));
  ASSERT_TRUE(tree.Find("/note")->Set(std::string("changed"), buffers));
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
    ASSERT_TRUE(tree.Find("/text")->Set(temporary, buffers));
    ASSERT_TRUE(tree.Find("/tooltip")->Set(temporary + "!", buffers));
  }  // the source strings are gone; the props must still be valid
  EXPECT_EQ(props.text, "Waiting for a truck");
  EXPECT_STREQ(props.tooltip, "Waiting for a truck!");
  EXPECT_EQ(buffers.StringCount(), 2U);
}

TEST(FieldSet, RejectsTheWrongAlternativeWithThePath) {
  BadgeProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props);
  const Expected<void> result = tree.Find("/filled")->Set(std::string("yes"), buffers);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message, "Expected a bool value for 'filled'");
  EXPECT_EQ(result.error().context, "/filled");
  EXPECT_FALSE(tree.Find("/limit")->Set(std::int64_t{1}, buffers));  // unsigned wants uint64
}

TEST(FieldSet, RejectsIntegersThatDoNotFit) {
  BadgeProps props;
  ArgBuffers buffers;
  const FieldTree tree = Reflect(props);
  const Expected<void> result = tree.Find("/count")->Set(std::int64_t{1'099'511'627'776}, buffers);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message, "1099511627776 is out of range for 'count' (int)");
  EXPECT_EQ(props.count, 3);
}

}  // namespace
}  // namespace dsb::describe
