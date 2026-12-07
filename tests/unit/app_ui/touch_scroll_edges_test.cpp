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

}  // namespace
}  // namespace dsb::app_ui
