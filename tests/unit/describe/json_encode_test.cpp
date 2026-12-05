#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/json_codec.h"
#include "dsb/describe/reflector.h"

#include "support/sample_components.h"

namespace dsb::describe {
namespace {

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
  EXPECT_EQ(DumpJson(json["accent"]), "[0.42,0.55,1.0,1.0]");
  EXPECT_EQ(DumpJson(json["padding"]), "[12.0,8.0]");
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
  EXPECT_TRUE(json["highlight"].is_null());
  EXPECT_EQ(DumpJson(json["footer"]), R"({"primaryLabel":"Save","secondaryLabel":"Cancel"})");
  EXPECT_EQ(DumpJson(json["tags"]), R"(["urgent","export"])");
  EXPECT_EQ(DumpJson(json["weights"]), "[0.25,0.75]");
  EXPECT_EQ(DumpJson(json["columns"][0]), R"({"title":"Order","width":120.0,"sortable":true})");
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
  EXPECT_EQ(FieldToJson(*tree.Find("/text")), Json("Received"));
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

}  // namespace
}  // namespace dsb::describe
