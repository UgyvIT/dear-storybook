#include "dsb/describe/control_hint.h"

#include <limits>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/describe/field.h"
#include "dsb/describe/reflector.h"

#include "support/field_at.h"
#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using dsb::testing::FieldAt;

ControlHint ControlOf(const FieldTree& tree, std::string_view path) {
  return ChooseControl(FieldAt(tree, path));
}

TEST(ChooseControl, PicksSlidersOnlyForFullRanges) {
  sample::BadgeProps props;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(ControlOf(tree, "/maxWidth"), ControlHint::kSlider);
  EXPECT_EQ(ControlOf(tree, "/limit"), ControlHint::kDrag);
}

Field Number(FieldKind kind, double min, double max) {
  Field field;
  field.kind = kind;
  field.meta.min = min;
  field.meta.max = max;
  return field;
}

// A slider takes at most half of what its type holds (ImGui asserts past that), so a wider
// range, such as "any value from 0", gets a drag.
TEST(ChooseControl, LeavesRangesTooWideForASliderToADrag) {
  constexpr double kMaxDouble = std::numeric_limits<double>::max();
  constexpr double kTwoTo62 = 4611686018427387904.0;
  constexpr double kTwoTo63 = 9223372036854775808.0;
  EXPECT_EQ(ChooseControl(Number(FieldKind::kFloat, 0.0, kMaxDouble)), ControlHint::kDrag);
  EXPECT_EQ(ChooseControl(Number(FieldKind::kFloat, -kMaxDouble, 0.0)), ControlHint::kDrag);
  EXPECT_EQ(ChooseControl(Number(FieldKind::kFloat, 0.0, kMaxDouble / 2.0)), ControlHint::kSlider);
  EXPECT_EQ(ChooseControl(Number(FieldKind::kInt, -kTwoTo62, kTwoTo62)), ControlHint::kDrag);
  EXPECT_EQ(ChooseControl(Number(FieldKind::kInt, -kTwoTo62, kTwoTo62 - 1024.0)),
            ControlHint::kSlider);
  EXPECT_EQ(ChooseControl(Number(FieldKind::kInt, -kTwoTo62 - 1024.0, 0.0)), ControlHint::kDrag);
  EXPECT_EQ(ChooseControl(Number(FieldKind::kUInt, 0.0, kTwoTo63)), ControlHint::kDrag);
  EXPECT_EQ(ChooseControl(Number(FieldKind::kUInt, 0.0, kTwoTo63 - 2048.0)), ControlHint::kSlider);
  EXPECT_EQ(ChooseControl(Number(FieldKind::kFloat, std::numeric_limits<double>::quiet_NaN(), 1.0)),
            ControlHint::kDrag);
}

TEST(ChooseControl, PicksTextControlsFromStringMetadata) {
  sample::BadgeProps props;
  const FieldTree tree = Reflect(props);
  EXPECT_EQ(ControlOf(tree, "/text"), ControlHint::kText);
  EXPECT_EQ(ControlOf(tree, "/note"), ControlHint::kMultiline);
  EXPECT_EQ(ControlOf(tree, "/tooltip"), ControlHint::kSuggest);
}

TEST(ChooseControl, MapsTheRemainingKinds) {
  sample::BadgeProps badge;
  sample::CardProps card;
  sample::TableProps table;
  const FieldTree badge_tree = Reflect(badge);
  const FieldTree card_tree = Reflect(card);
  const FieldTree table_tree = Reflect(table);
  EXPECT_EQ(ControlOf(badge_tree, "/filled"), ControlHint::kCheckbox);
  EXPECT_EQ(ControlOf(badge_tree, "/tone"), ControlHint::kCombo);
  EXPECT_EQ(ControlOf(card_tree, "/accent"), ControlHint::kColor);
  EXPECT_EQ(ControlOf(card_tree, "/padding"), ControlHint::kVec2);
  EXPECT_EQ(ControlOf(card_tree, "/footer"), ControlHint::kGroup);
  EXPECT_EQ(ControlOf(table_tree, "/highlight"), ControlHint::kOptional);
  EXPECT_EQ(ControlOf(table_tree, "/columns"), ControlHint::kList);
}

TEST(ControlHintName, NamesEveryHint) {
  EXPECT_EQ(ControlHintName(ControlHint::kCheckbox), "checkbox");
  EXPECT_EQ(ControlHintName(ControlHint::kSlider), "slider");
  EXPECT_EQ(ControlHintName(ControlHint::kDrag), "drag");
  EXPECT_EQ(ControlHintName(ControlHint::kCombo), "combo");
  EXPECT_EQ(ControlHintName(ControlHint::kText), "text");
  EXPECT_EQ(ControlHintName(ControlHint::kMultiline), "multiline");
  EXPECT_EQ(ControlHintName(ControlHint::kSuggest), "suggest");
  EXPECT_EQ(ControlHintName(ControlHint::kColor), "color");
  EXPECT_EQ(ControlHintName(ControlHint::kVec2), "vec2");
  EXPECT_EQ(ControlHintName(ControlHint::kGroup), "group");
  EXPECT_EQ(ControlHintName(ControlHint::kOptional), "optional");
  EXPECT_EQ(ControlHintName(ControlHint::kList), "list");
}

}  // namespace
}  // namespace dsb::describe
