#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/json_codec.h"
#include "dsb/describe/reflector.h"

#include "support/expected_access.h"
#include "support/field_at.h"
#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using dsb::testing::FieldAt;
using dsb::testing::ValueOf;
using sample::BadgeProps;
using sample::CardProps;
using sample::TableProps;
using sample::Tone;

Json Parse(std::string_view text) {
  return ValueOf(ParseJson(text));
}

// The message ApplyJson fails with for `json` on fresh props; empty when it succeeds.
template <class Props>
std::string Refusal(std::string_view json) {
  Props props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  const Expected<void> result = ApplyJson(tree, Parse(json), buffers);
  return result ? std::string() : result.error().message;
}

// A viewed list of bool, which ArgBuffers cannot keep in a std::vector<bool>.
constexpr std::array kDefaultDays{true, false};

struct DaysProps {
  std::span<const bool> days = kDefaultDays;
};

template <class V>
void Describe(DaysProps& p, V& v) {
  v.field("days", p.days);
}

// Null and {} leave the props as they are; anything else asks ApplyJson, even what it refuses.
TEST(HasOverrides, TellsNullAndAnEmptyObjectFromEverythingElse) {
  EXPECT_FALSE(HasOverrides(Json()));
  EXPECT_FALSE(HasOverrides(Json::object()));
  EXPECT_TRUE(HasOverrides(Parse(R"({"text":"Waiting"})")));
  EXPECT_TRUE(HasOverrides(Json::array()));
  EXPECT_TRUE(HasOverrides(Json(0)));
}

TEST(ApplyJson, OverridesOnlyTheNamedMembers) {
  BadgeProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  ASSERT_TRUE(
      ApplyJson(tree, Parse(R"({"text":"Waiting","tone":"Warning","maxWidth":140})"), buffers));
  EXPECT_EQ(props.text, "Waiting");
  EXPECT_EQ(props.tone, Tone::Warning);
  EXPECT_FLOAT_EQ(props.maxWidth, 140.0F);
  EXPECT_TRUE(props.filled);  // untouched
  EXPECT_EQ(props.count, 3);
}

TEST(ApplyJson, RoundTripsEveryKind) {
  TableProps changed;
  changed.weights = {0.1F, 0.2F, 0.3F};
  changed.highlight = 42.5F;
  changed.footer.reset();
  changed.rows = {"x"};
  const Json expected = ToJson(Reflect(changed));

  TableProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  ASSERT_TRUE(ApplyJson(tree, expected, buffers));
  EXPECT_EQ(ToJson(tree), expected);
  EXPECT_EQ(ToJson(Reflect(props)), expected);  // the tree was kept in step with the props
}

TEST(ApplyJson, ReplacesListsWithValueInitializedElements) {
  TableProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  ASSERT_TRUE(ApplyJson(tree, Parse(R"({"columns":[{"title":"Id"},{"width":40}]})"), buffers));
  ASSERT_EQ(props.columns.size(), 2U);
  EXPECT_EQ(props.columns[0].title, "Id");
  EXPECT_FLOAT_EQ(props.columns[0].width, 0.0F);
  EXPECT_EQ(props.columns[1].title, "Column");  // the member's default initializer
  EXPECT_FLOAT_EQ(props.columns[1].width, 40.0F);
  EXPECT_EQ(sample::kDefaultColumns[0].title, "Order");  // static defaults untouched
}

TEST(ApplyJson, EngagesUpdatesAndResetsOptionals) {
  TableProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  ASSERT_TRUE(
      ApplyJson(tree, Parse(R"({"highlight":12,"footer":{"primaryLabel":"Go"}})"), buffers));
  EXPECT_EQ(props.highlight, std::optional<float>(12.0F));
  ASSERT_TRUE(props.footer.has_value());
  EXPECT_EQ(props.footer.value_or(sample::CardFooter{}).primaryLabel, "Go");
  EXPECT_EQ(props.footer.value_or(sample::CardFooter{}).secondaryLabel, "Cancel");

  ASSERT_TRUE(ApplyJson(tree, Parse(R"({"footer":null})"), buffers));
  EXPECT_FALSE(props.footer.has_value());
  EXPECT_TRUE(FieldAt(tree, "/footer").children.empty());
}

TEST(ApplyJson, AcceptsLenientInputForms) {
  CardProps card;
  BadgeProps badge;
  ArgBuffers buffers;
  FieldTree card_tree = Reflect(card, buffers);
  FieldTree badge_tree = Reflect(badge, buffers);
  ASSERT_TRUE(ApplyJson(card_tree, Parse(R"({"accent":"#FF000080","padding":[1,2]})"), buffers));
  EXPECT_FLOAT_EQ(card.accent.x, 1.0F);
  EXPECT_NEAR(card.accent.w, 0.5F, 0.003F);
  ASSERT_TRUE(ApplyJson(card_tree, Parse(R"({"accent":[0.1,0.2,0.3]})"), buffers));
  EXPECT_FLOAT_EQ(card.accent.w, 1.0F);
  ASSERT_TRUE(ApplyJson(badge_tree, Parse(R"({"count":7.0,"tone":3,"limit":5.0})"), buffers));
  EXPECT_EQ(badge.count, 7);
  EXPECT_EQ(badge.tone, Tone::Warning);
  EXPECT_EQ(badge.limit, 5U);
  // An enum's value is an integer too: 2.0 used to be refused where 7.0 was taken for an int.
  ASSERT_TRUE(ApplyJson(badge_tree, Parse(R"({"tone":2.0})"), buffers));
  EXPECT_EQ(badge.tone, Tone::Success);
  EXPECT_EQ(Refusal<BadgeProps>(R"({"tone":2.5})"),
            "'tone' expects an enumerator name or its value, got number 2.5");
}

// JSON built in C++ holds an int as a signed number, which parsed text never does for 5.
TEST(ApplyJson, TakesASignedNonNegativeIntegerForAnUnsignedField) {
  BadgeProps badge;
  ArgBuffers buffers;
  FieldTree tree = Reflect(badge, buffers);
  ASSERT_TRUE(ApplyJson(tree, Json{{"limit", 5}}, buffers));
  EXPECT_EQ(badge.limit, 5U);
  const Expected<void> negative = ApplyJson(tree, Json{{"limit", -3}}, buffers);
  ASSERT_FALSE(negative);
  EXPECT_EQ(negative.error().message, "-3 is out of range for 'limit' (unsigned int)");
}

TEST(ApplyJson, SuggestsTheClosestNameForUnknownFields) {
  BadgeProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  const Expected<void> result = ApplyJson(tree, Parse(R"({"maxWidht":1})"), buffers);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message, "Unknown field 'maxWidht'; did you mean 'maxWidth'?");
  EXPECT_EQ(result.error().context, "/maxWidht");
}

TEST(ApplyJson, ListsTheFieldsWhenNothingIsClose) {
  CardProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  const Expected<void> result = ApplyJson(tree, Parse(R"({"footer":{"zzz":1}})"), buffers);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message, "Unknown field 'zzz' (fields: primaryLabel, secondaryLabel)");
  EXPECT_EQ(result.error().context, "/footer/zzz");
}

TEST(ApplyJson, WritesAViewedListOfBool) {
  DaysProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  EXPECT_EQ(ToJson(tree), Parse(R"({"days":[true,false]})"));
  ASSERT_TRUE(ApplyJson(tree, Parse(R"({"days":[false,true,true]})"), buffers));
  EXPECT_EQ(ToJson(tree), Parse(R"({"days":[false,true,true]})"));
  ASSERT_EQ(props.days.size(), 3U);
  EXPECT_TRUE(props.days[2]);
  EXPECT_TRUE(kDefaultDays[0]);  // static defaults untouched
}

TEST(ApplyJson, ReportsUnknownEnumeratorsWithTheChoices) {
  BadgeProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  const Expected<void> result = ApplyJson(tree, Parse(R"({"tone":"Warnign"})"), buffers);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message,
            "'tone' has no enumerator 'Warnign'; did you mean 'Warning'? "
            "(one of: Neutral, Info, Success, Warning, Danger)");
}

TEST(ApplyJson, ReportsWrongTypesWithTheNestedPointer) {
  TableProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  const Expected<void> result =
      ApplyJson(tree, Parse(R"({"columns":[{"title":"A"},{"width":"wide"}]})"), buffers);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message, R"('width' expects a number, got string "wide")");
  EXPECT_EQ(result.error().context, "/columns/1/width");
}

TEST(ApplyJson, RejectsValuesThatDoNotFit) {
  BadgeProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  EXPECT_FALSE(ApplyJson(tree, Parse(R"({"limit":-1})"), buffers));
  EXPECT_FALSE(ApplyJson(tree, Parse(R"({"count":1.5})"), buffers));
  EXPECT_FALSE(ApplyJson(tree, Parse(R"({"count":99999999999})"), buffers));
  EXPECT_FALSE(ApplyJson(tree, Parse(R"({"maxWidth":1e300})"), buffers));
  EXPECT_FALSE(ApplyJson(tree, Parse(R"({"filled":1})"), buffers));
  EXPECT_FALSE(ApplyJson(tree, Parse(R"([1])"), buffers));
}

enum class Size : std::uint8_t { kSmall, kLarge };

struct SizeProps {
  Size size = Size::kSmall;
};

template <class V>
void Describe(SizeProps& p, V& v) {
  v.field("size", p.size);
}

// One wording whether the number is past int64 or only past the field's own type, which for an
// enum is the enum rather than its underlying type.
TEST(ApplyJson, SaysWhichIntegersAreOutOfRangeOrNotIntegers) {
  EXPECT_EQ(Refusal<BadgeProps>(R"({"count":18446744073709551615})"),
            "18446744073709551615 is out of range for 'count' (int)");
  EXPECT_EQ(Refusal<BadgeProps>(R"({"count":99999999999})"),
            "99999999999 is out of range for 'count' (int)");
  EXPECT_EQ(Refusal<SizeProps>(R"({"size":300})"), "300 is out of range for 'size' (Size)");
  EXPECT_EQ(Refusal<BadgeProps>(R"({"count":1e19})"), "1e+19 is out of range for 'count' (int)");
  EXPECT_EQ(Refusal<BadgeProps>(R"({"limit":-3.0})"),
            "-3.0 is out of range for 'limit' (unsigned int)");
  EXPECT_EQ(Refusal<BadgeProps>(R"({"limit":2.5})"),
            "'limit' expects a non-negative integer, got number 2.5");
  EXPECT_EQ(Refusal<BadgeProps>(R"({"limit":"ten"})"),
            R"('limit' expects a non-negative integer, got string "ten")");
  EXPECT_EQ(Refusal<BadgeProps>(R"({"tone":true})"),
            "'tone' expects an enumerator name or its value, got boolean true");
}

struct OffsetProps {
  std::int64_t offset = 0;
};

template <class V>
void Describe(OffsetProps& p, V& v) {
  v.field("offset", p.offset);
}

// A number below INT64_MIN parses as the double -2^63, which used to pass for INT64_MIN itself.
TEST(ApplyJson, RefusesIntegersBelowTheInt64Range) {
  EXPECT_EQ(Refusal<OffsetProps>(R"({"offset":-9223372036854775808})"), "");
  const std::string below = Refusal<OffsetProps>(R"({"offset":-9223372036854775809})");
  // The type is spelled as the platform's int64_t is.
  EXPECT_TRUE(below.starts_with("-9.223372036854776e+18 is out of range for 'offset' (")) << below;
}

TEST(ApplyJson, RejectsStructsAndListsGivenAnotherKindOfValue) {
  EXPECT_EQ(Refusal<CardProps>(R"({"footer":5})"), "'footer' expects an object, got integer 5");
  EXPECT_EQ(Refusal<TableProps>(R"({"columns":{"title":"A"}})"),
            "'columns' expects an array, got object");
}

TEST(ApplyJson, RejectsColoursAndVectorsOfTheWrongShape) {
  constexpr std::string_view kColour =
      R"('accent' expects a colour ([r, g, b], [r, g, b, a] or "#RRGGBB[AA]"), got )";
  EXPECT_EQ(Refusal<CardProps>(R"({"accent":"#12"})"), std::string(kColour) + R"(string "#12")");
  EXPECT_EQ(Refusal<CardProps>(R"({"accent":[1,2]})"), std::string(kColour) + "array");
  EXPECT_EQ(Refusal<CardProps>(R"({"accent":[1,"x",3]})"), std::string(kColour) + "array");
  EXPECT_EQ(Refusal<CardProps>(R"({"accent":[1e300,0,0]})"), std::string(kColour) + "array");
  EXPECT_EQ(Refusal<CardProps>(R"({"padding":[1,2,3]})"),
            "'padding' expects a vector [x, y], got array");
  EXPECT_EQ(Refusal<CardProps>(R"({"accent":[1,0.5,0.25],"padding":[4,2]})"), "");
}

}  // namespace
}  // namespace dsb::describe
