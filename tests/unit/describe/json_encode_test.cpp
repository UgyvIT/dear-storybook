#include <limits>
#include <string_view>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/json_codec.h"
#include "dsb/describe/reflector.h"

#include "support/field_at.h"
#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using dsb::testing::FieldAt;
using sample::BadgeProps;
using sample::CardProps;
using sample::TableProps;

TEST(ToJson, EncodesScalarsInDeclarationOrder) {
  BadgeProps props;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(DumpJson(ToJson(tree)),
            R"({"text":"Received","tone":"Info","filled":true,"maxWidth":0.0,"count":3,)"
            R"("limit":10,"ratio":0.5,"note":"owned","tooltip":"Status of the order"})");
}

TEST(ToJson, WritesFloatsInTheShortestFormTheAuthorWrote) {
  CardProps props;
  const FieldTree tree = Reflect(props);
  const Json json = ToJson(tree);
  EXPECT_EQ(DumpJson(json.at("accent")), "[0.42,0.55,1.0,1.0]");
  EXPECT_EQ(DumpJson(json.at("padding")), "[12.0,8.0]");
}

TEST(ToJson, EncodesGroupsAsNestedObjects) {
  CardProps props;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(DumpJson(ToJson(tree)["footer"]),
            R"({"primaryLabel":"Save","secondaryLabel":"Cancel"})");
}

TEST(ToJson, EncodesOptionalsAsValueOrNullAndListsAsArrays) {
  TableProps props;
  const FieldTree tree = Reflect(props);
  const Json json = ToJson(tree);
  EXPECT_TRUE(json.at("highlight").is_null());
  EXPECT_EQ(DumpJson(json.at("footer")), R"({"primaryLabel":"Save","secondaryLabel":"Cancel"})");
  EXPECT_EQ(DumpJson(json.at("tags")), R"(["urgent","export"])");
  EXPECT_EQ(DumpJson(json.at("weights")), "[0.25,0.75]");
  EXPECT_EQ(DumpJson(json.at("columns").at(0)),
            R"({"title":"Order","width":120.0,"sortable":true})");
}

TEST(ToJson, FallsBackToTheIntegerForEnumValuesWithoutAName) {
  BadgeProps props;
  props.tone = static_cast<sample::Tone>(42);
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(ToJson(tree)["tone"], Json(42));
}

TEST(FieldToJson, EncodesASingleField) {
  BadgeProps props;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(FieldToJson(FieldAt(tree, "/text")), Json("Received"));
}

TEST(ToJsonDiff, IsEmptyForTheDefaults) {
  BadgeProps current;
  BadgeProps defaults;
  EXPECT_EQ(DumpJson(ToJsonDiff(Reflect(current), Reflect(defaults))), "{}");
}

TEST(ToJsonDiff, ContainsOnlyChangedFields) {
  BadgeProps current;
  current.text = "Waiting for truck";
  current.tone = sample::Tone::Warning;
  BadgeProps defaults;
  EXPECT_EQ(DumpJson(ToJsonDiff(Reflect(current), Reflect(defaults))),
            R"({"text":"Waiting for truck","tone":"Warning"})");
}

TEST(ToJsonDiff, UsesPartialObjectsForGroupsAndWholeValuesForContainers) {
  TableProps current;
  current.weights.push_back(1.0F);
  current.footer = sample::CardFooter{.primaryLabel = "Save", .secondaryLabel = "Back"};
  TableProps defaults;
  EXPECT_EQ(
      DumpJson(ToJsonDiff(Reflect(current), Reflect(defaults))),
      R"({"weights":[0.25,0.75,1.0],"footer":{"primaryLabel":"Save","secondaryLabel":"Back"}})");

  CardProps card;
  card.footer.secondaryLabel = "Back";
  CardProps card_defaults;
  EXPECT_EQ(DumpJson(ToJsonDiff(Reflect(card), Reflect(card_defaults))),
            R"({"footer":{"secondaryLabel":"Back"}})");
}

TEST(ToJsonDiff, CountsANanAsAChange) {
  BadgeProps current;
  current.maxWidth = std::numeric_limits<float>::quiet_NaN();
  BadgeProps defaults;
  EXPECT_TRUE(ToJsonDiff(Reflect(current), Reflect(defaults)).contains("maxWidth"));
}

constexpr float kNan = std::numeric_limits<float>::quiet_NaN();

// The field at `path` of two props, as SameFieldValue sees them.
template <class Props>
bool SameField(Props a, Props b, std::string_view path) {
  return SameFieldValue(FieldAt(Reflect(a), path), FieldAt(Reflect(b), path));
}

TEST(SameFieldValue, TakesANanForTheSameAsANanOnly) {
  constexpr std::string_view kMaxWidth = "/maxWidth";
  BadgeProps nan;
  nan.maxWidth = kNan;
  EXPECT_TRUE(SameField(nan, nan, kMaxWidth));
  EXPECT_FALSE(SameField(nan, BadgeProps{}, kMaxWidth));
  EXPECT_FALSE(SameField(BadgeProps{}, nan, kMaxWidth));
  EXPECT_TRUE(SameField(BadgeProps{}, BadgeProps{}, kMaxWidth));
}

TEST(SameFieldValue, ComparesListsAndGroupsMemberByMember) {
  constexpr std::string_view kWeights = "/weights";
  TableProps nan;
  nan.weights = {0.25F, kNan};
  TableProps longer;
  longer.weights = {0.25F, 0.75F, 1.0F};
  EXPECT_TRUE(SameField(nan, nan, kWeights));
  EXPECT_FALSE(SameField(nan, TableProps{}, kWeights));
  EXPECT_FALSE(SameField(longer, TableProps{}, kWeights));

  constexpr std::string_view kFooter = "/footer";
  CardProps back;
  back.footer.secondaryLabel = "Back";
  EXPECT_TRUE(SameField(CardProps{}, CardProps{}, kFooter));
  EXPECT_FALSE(SameField(back, CardProps{}, kFooter));
}

}  // namespace
}  // namespace dsb::describe
