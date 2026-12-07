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

}  // namespace
}  // namespace dsb::app_ui
