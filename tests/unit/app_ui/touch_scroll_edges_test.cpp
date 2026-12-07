// Touch scrolling where it meets the rest of the UI: what it must leave alone, and touches that
// come close together.

#include <gtest/gtest.h>
#include <imgui.h>

#include "touch_scroll_scene.h"

namespace dsb::app_ui {
namespace {

// The list scrolls only up and down: a flick mostly sideways flings at its vertical speed alone,
// and a tap goes through as soon as that is slow, however fast the finger went sideways.
TEST_F(TouchScrollTest, AFlingMovesOnlyAlongWhatScrolls) {
  Frames(2);
  const ImVec2 end = Drag(list_, ImVec2(-100.0F, -15.0F), 5, 0.01);  // 2000 px/s across, 300 down
  Touch(Phase::kUp, end, time_);
  Frames(45);  // 300 px/s slows to about 30 px/s
  Touch(Phase::kDown, list_, time_ + 1.0);
  Frames(2);
  Touch(Phase::kUp, list_, time_ + 1.1);
  Frames();
  EXPECT_EQ(clicks_, 1);
}

// A modal popup blocks the windows below it from a finger, as it does from the mouse.
TEST_F(TouchScrollTest, ADragBesideAModalScrollsNothingBelowIt) {
  modal_ = true;
  Frames(2);
  const ImVec2 end = Drag(list_, ImVec2(0.0F, -100.0F), 5, 0.1);
  Touch(Phase::kUp, end, time_ + 0.5);
  Frames();
  EXPECT_FLOAT_EQ(list_scroll_, 0.0F);
  EXPECT_FLOAT_EQ(scene_scroll_, 0.0F);
}

// Touches come in between frames: a scroll that ends and a flick elsewhere within one frame each
// move their own content, and a second scroll of the same list goes on from the first.
TEST_F(TouchScrollTest, TwoScrollsWithinAFrameEachMoveTheirOwn) {
  Frames(2);
  Drag(list_, ImVec2(0.0F, -30.0F), 1, 1.0);
  Touch(Phase::kMove, ImVec2(list_.x, list_.y - 70.0F), 2.5);
  Touch(Phase::kUp, ImVec2(list_.x, list_.y - 70.0F), 3.0);  // held still: no fling
  Touch(Phase::kDown, wide_, 3.1);
  Touch(Phase::kMove, ImVec2(wide_.x - 50.0F, wide_.y), 3.12);
  Touch(Phase::kUp, ImVec2(wide_.x - 50.0F, wide_.y), 3.13);
  Frames();
  EXPECT_FLOAT_EQ(list_scroll_, 70.0F);
  EXPECT_GT(wide_scroll_, 50.0F);
  Touch(Phase::kDown, list_, 4.0);
  Frames();
  Touch(Phase::kMove, ImVec2(list_.x, list_.y - 30.0F), 5.0);
  Frames(1);
  Touch(Phase::kUp, ImVec2(list_.x, list_.y - 40.0F), 6.0);
  Touch(Phase::kDown, list_, 6.1);
  Touch(Phase::kMove, ImVec2(list_.x, list_.y - 50.0F), 6.2);
  Touch(Phase::kUp, ImVec2(list_.x, list_.y - 50.0F), 7.0);
  Frames();
  EXPECT_FLOAT_EQ(list_scroll_, 70.0F + 40.0F + 50.0F);
}

}  // namespace
}  // namespace dsb::app_ui
