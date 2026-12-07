#include <gtest/gtest.h>
#include <imgui.h>

#include "controls_harness.h"
#include "support/sample_components.h"

namespace dsb::controls {
namespace {

using testing::BadgeTab;
using testing::ControlsHarness;

class ResetTest : public ::testing::Test {
 protected:
  void SetUp() override { panel_.Input().Frames(2); }

  void UncheckFilled() {
    panel_.Input().Tab(BadgeTab::kFilled);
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
  panel_.Input().Tab(BadgeTab::kTooltip - BadgeTab::kFilled
                     + 2);  // past the tooltip's options to "Reset all"
  panel_.Input().Press(ImGuiKey_Space);
  EXPECT_EQ(panel_.ResetAlls(), 1);
  EXPECT_TRUE(panel_.Value().filled);
}

TEST_F(ResetTest, OffersResetAllOnlyOnceSomethingDiffers) {
  panel_.Input().Tab(BadgeTab::kTooltip
                     + 1);  // the tooltip's options button, the last enabled item
  const float last = panel_.Input().FocusedRect().min.y;
  panel_.Input().Tab();
  EXPECT_LT(panel_.Input().FocusedRect().min.y, last);  // wrapped around to the top
  EXPECT_EQ(panel_.ResetAlls(), 0);
}

}  // namespace
}  // namespace dsb::controls
