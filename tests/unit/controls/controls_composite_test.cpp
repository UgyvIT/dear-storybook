#include <optional>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "controls_harness.h"
#include "support/sample_components.h"

namespace dsb::controls {
namespace {

using testing::ControlsHarness;

struct OptionalProps {
  std::optional<float> highlight;
  std::optional<sample::CardFooter> footer = sample::CardFooter{};
};

template <class V>
void Describe(OptionalProps& p, V& v) {
  v.field("highlight", p.highlight).range(0, 100).unit("%");
  v.field("footer", p.footer);
}

struct GroupProps {
  sample::CardFooter footer;
  sample::Color tint{0.42F, 0.55F, 1.0F, 1.0F};
};

template <class V>
void Describe(GroupProps& p, V& v) {
  v.field("footer", p.footer);
  v.field("tint", p.tint);
}

class OptionalControlsTest : public ::testing::Test {
 protected:
  void SetUp() override { panel_.Input().Frames(2); }

  ControlsHarness<OptionalProps> panel_;
};

TEST_F(OptionalControlsTest, EngagesAnOptionalAtTheElementDefault) {
  panel_.Input().Tab();  // highlight's "set" checkbox
  panel_.Input().Press(ImGuiKey_Space);
  EXPECT_EQ(panel_.Value().highlight, std::optional<float>(0.0F));
  EXPECT_EQ(panel_.StructuralEdits(), 1);
}

TEST_F(OptionalControlsTest, EditsAnEngagedScalarBesideItsCheckbox) {
  panel_.Input().Tab();
  panel_.Input().Press(ImGuiKey_Space);
  panel_.Input().Tab();  // the slider next to the checkbox
  panel_.Input().Press(dsb::testing::WithCtrl(ImGuiKey_A));
  panel_.Input().Type("40");
  panel_.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(panel_.Value().highlight, std::optional<float>(40.0F));
}

TEST_F(OptionalControlsTest, ClearsAnOptional) {
  panel_.Input().Tab(2);  // footer's checkbox
  panel_.Input().Press(ImGuiKey_Space);
  EXPECT_FALSE(panel_.Value().footer.has_value());
}

TEST_F(OptionalControlsTest, EditsTheMembersOfAnEngagedGroup) {
  panel_.Input().Tab(3);  // footer's checkbox, then its primaryLabel
  panel_.Input().Press(dsb::testing::WithCtrl(ImGuiKey_A));
  panel_.Input().Type("Go");
  EXPECT_EQ(panel_.Value().footer.value_or(sample::CardFooter{}).primaryLabel, "Go");
}

class GroupControlsTest : public ::testing::Test {
 protected:
  void SetUp() override { panel_.Input().Frames(2); }

  ControlsHarness<GroupProps> panel_;
};

TEST_F(GroupControlsTest, EditsTheMembersOfAGroup) {
  panel_.Input().Tab(3);  // the header, primaryLabel, secondaryLabel
  panel_.Input().Press(dsb::testing::WithCtrl(ImGuiKey_A));
  panel_.Input().Type("Back");
  EXPECT_EQ(panel_.Value().footer.secondaryLabel, "Back");
}

TEST_F(GroupControlsTest, CollapsesAGroup) {
  const float open = panel_.ContentHeight();
  panel_.Input().Tab();
  panel_.Input().Press(ImGuiKey_LeftArrow);
  EXPECT_LT(panel_.ContentHeight(), open);
}

TEST_F(GroupControlsTest, TakesAColourAsHex) {
  panel_.Input().Tab(4);  // after the group: the colour's hex box
  panel_.Input().Press(dsb::testing::WithCtrl(ImGuiKey_A));
  panel_.Input().Type("#FF000080");
  panel_.Input().Press(ImGuiKey_Enter);
  EXPECT_FLOAT_EQ(panel_.Value().tint.x, 1.0F);
  EXPECT_FLOAT_EQ(panel_.Value().tint.y, 0.0F);
  EXPECT_FLOAT_EQ(panel_.Value().tint.w, 128.0F / 255.0F);
}

struct OffsetProps {
  sample::Size2 offset{.x = 0.5F, .y = 0.0F};
};

template <class V>
void Describe(OffsetProps& p, V& v) {
  v.field("offset", p.offset).step(0.25);
}

// Each of a vec2's numbers stays on the step's grid, as a number field's does.
TEST(Vec2Controls, StepsEachNumber) {
  ControlsHarness<OffsetProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab();  // opens x as text
  panel.Input().Press(dsb::testing::WithCtrl(ImGuiKey_A));
  panel.Input().Type("0.13");
  panel.Input().Press(ImGuiKey_Enter);
  EXPECT_FLOAT_EQ(panel.Value().offset.x, 0.25F);
  EXPECT_FLOAT_EQ(panel.Value().offset.y, 0.0F);
}

}  // namespace
}  // namespace dsb::controls
