#include <gtest/gtest.h>
#include <imgui.h>

#include "controls_harness.h"
#include "support/sample_components.h"

namespace dsb::controls {
namespace {

using testing::ControlsHarness;

// BadgeProps in Tab order: text, tone, filled, maxWidth, count, limit, ratio, note, tooltip and
// its options button, then "Reset all" once anything differs. A modified field's reset button
// comes just before its editor.
constexpr int kFilled = 3;
constexpr int kTooltip = 9;

class ResetTest : public ::testing::Test {
 protected:
  void SetUp() override { panel_.Input().Frames(2); }

  void UncheckFilled() {
    panel_.Input().Tab(kFilled);
    panel_.Input().Press(ImGuiKey_Space);
    ASSERT_FALSE(panel_.Value().filled);
  }

  ControlsHarness<sample::BadgeProps> panel_;
};

TEST_F(ResetTest, ResetsAModifiedField) {
  UncheckFilled();
  panel_.Input().Press(dsb::testing::WithShift(ImGuiKey_Tab));  // back to the row's reset button
  panel_.Input().Press(ImGuiKey_Space);
  EXPECT_TRUE(panel_.Value().filled);
  EXPECT_EQ(panel_.ChangedFrames(), 2);
  EXPECT_EQ(panel_.StructuralEdits(), 0);
}

TEST_F(ResetTest, ResetsEverythingWithResetAll) {
  UncheckFilled();
  panel_.Input().Tab(kTooltip - kFilled + 2);  // past the tooltip's options to "Reset all"
  panel_.Input().Press(ImGuiKey_Space);
  EXPECT_EQ(panel_.ResetAlls(), 1);
  EXPECT_TRUE(panel_.Value().filled);
}

TEST_F(ResetTest, OffersResetAllOnlyOnceSomethingDiffers) {
  panel_.Input().Tab(kTooltip + 1);  // the tooltip's options button, the last enabled item
  const float last = panel_.Input().FocusedRect().min.y;
  panel_.Input().Tab();
  EXPECT_LT(panel_.Input().FocusedRect().min.y, last);  // wrapped around to the top
  EXPECT_EQ(panel_.ResetAlls(), 0);
}

}  // namespace
}  // namespace dsb::controls
