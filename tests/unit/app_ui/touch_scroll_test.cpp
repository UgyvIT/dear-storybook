#include <cmath>

#include <gtest/gtest.h>
#include <imgui.h>

#include "touch_scroll_scene.h"

namespace dsb::app_ui {
namespace {

TEST_F(TouchScrollTest, TheListFollowsTheFingerOneToOne) {
  Frames(2);
  const ImVec2 end = Drag(list_, ImVec2(0.0F, -200.0F), 10, 0.1);
  Touch(Phase::kUp, end, time_ + 0.5);  // held still before lifting: no fling
  Frames();
  EXPECT_FLOAT_EQ(list_scroll_, 200.0F);
  EXPECT_FLOAT_EQ(scene_scroll_, 0.0F);
  EXPECT_FALSE(translator_.Flinging());
  EXPECT_EQ(clicks_, 0);
}

TEST_F(TouchScrollTest, AQuickReleaseFlingsOnAndSlowsToAStop) {
  Frames(2);
  const ImVec2 end = Drag(list_, ImVec2(0.0F, -150.0F), 5, 0.01);  // 3000 px/s
  Touch(Phase::kUp, end, time_);
  Frames(1);
  EXPECT_TRUE(translator_.Flinging());
  EXPECT_TRUE(translator_.Busy());
  Frames(10);
  const float flung = list_scroll_;
  EXPECT_GT(flung, 300.0F);
  Frames(600);
  EXPECT_FALSE(translator_.Flinging());
  EXPECT_FALSE(translator_.Busy());
  // About the speed times the time constant beyond the drag: 3000 px/s x 0.325 s.
  EXPECT_NEAR(list_scroll_, 150.0F + 975.0F, 40.0F);
  const float stopped = list_scroll_;
  Frames(10);
  EXPECT_FLOAT_EQ(list_scroll_, stopped);
}

// A touch the system takes away, as for an incoming call, ends where the finger was: however
// fast it moved, the list does not glide on.
TEST_F(TouchScrollTest, ACancelledScrollStopsWithoutAFling) {
  Frames(2);
  const ImVec2 end = Drag(list_, ImVec2(0.0F, -150.0F), 5, 0.01);  // fast enough to fling
  Touch(Phase::kCancel, end, time_);
  Frames(1);
  EXPECT_FALSE(translator_.Scrolling());
  EXPECT_FALSE(translator_.Flinging());
  const float stopped = list_scroll_;
  Frames(10);
  EXPECT_FLOAT_EQ(list_scroll_, stopped);
  EXPECT_FLOAT_EQ(stopped, 150.0F);
  EXPECT_EQ(clicks_, 0);
}

TEST_F(TouchScrollTest, ATouchStopsAFlingAndDoesNotTap) {
  Frames(2);
  const ImVec2 end = Drag(list_, ImVec2(0.0F, -150.0F), 5, 0.01);
  Touch(Phase::kUp, end, time_);
  Frames(3);
  ASSERT_TRUE(translator_.Flinging());
  const int presses = presses_;
  Touch(Phase::kDown, list_, time_ + 0.1);
  Frames(1);
  EXPECT_FALSE(translator_.Flinging());
  const float caught = list_scroll_;
  Touch(Phase::kUp, list_, time_ + 0.2);
  Frames();
  EXPECT_FLOAT_EQ(list_scroll_, caught);
  EXPECT_EQ(clicks_, 0);
  EXPECT_EQ(presses_, presses);  // not even pressed
}

// Scrolled by something else while a finger holds it, the list goes on from there when the
// finger moves: it is not pulled back to where the finger had left it.
TEST_F(TouchScrollTest, AFingerGoesOnFromWhereSomethingElseScrolledTheList) {
  Frames(2);
  const ImVec2 at = Drag(list_, ImVec2(0.0F, -100.0F), 5, 0.1);
  ASSERT_FLOAT_EQ(list_scroll_, 100.0F);
  jump_list_to_ = 1000.0F;
  Frames(2);
  ASSERT_FLOAT_EQ(list_scroll_, 1000.0F);
  const ImVec2 moved(at.x, at.y - 50.0F);
  Touch(Phase::kMove, moved, time_ + 0.1);
  Frames(1);
  Touch(Phase::kUp, moved, time_ + 1.0);  // held still before lifting: no fling
  Frames();
  EXPECT_FLOAT_EQ(list_scroll_, 1050.0F);
}

// The finger that caught a fling scrolls on when it moves, as one that pressed the list does.
TEST_F(TouchScrollTest, AFingerThatCaughtAFlingScrollsOn) {
  Frames(2);
  const ImVec2 end = Drag(list_, ImVec2(0.0F, -150.0F), 5, 0.01);
  Touch(Phase::kUp, end, time_);
  Frames(3);
  ASSERT_TRUE(translator_.Flinging());
  Touch(Phase::kDown, list_, time_ + 0.1);
  Frames(1);
  const float caught = list_scroll_;
  for (int step = 1; step <= 10; ++step) {
    Touch(Phase::kMove, ImVec2(list_.x, list_.y - (10.0F * static_cast<float>(step))),
          time_ + 0.1 + (0.1 * step));
    Frames(1);
  }
  Touch(Phase::kUp, ImVec2(list_.x, list_.y - 100.0F), time_ + 2.0);
  Frames();
  EXPECT_FLOAT_EQ(list_scroll_, caught + 100.0F);
  EXPECT_EQ(clicks_, 0);
}

TEST_F(TouchScrollTest, AFlingStopsAtTheEnd) {
  Frames(2);
  const ImVec2 end = Drag(list_, ImVec2(0.0F, 150.0F), 5, 0.01);  // down: towards the top
  Touch(Phase::kUp, end, time_);
  Frames(2);
  EXPECT_FALSE(translator_.Flinging());
  EXPECT_FLOAT_EQ(list_scroll_, 0.0F);
}

TEST_F(TouchScrollTest, AFlingStopsAtAnEndBetweenTwoPixels) {
  Frames(2);
  ASSERT_NE(short_max_, std::round(short_max_));
  const ImVec2 end = Drag(short_, ImVec2(0.0F, -150.0F), 5, 0.01);  // towards the bottom
  Touch(Phase::kUp, end, time_);
  Frames(20);
  EXPECT_FALSE(translator_.Flinging());          // at the end, not gliding on against it
  EXPECT_NEAR(short_scroll_, short_max_, 1.0F);  // the window rounds its scroll
}

TEST_F(TouchScrollTest, ASlowGlideKeepsMovingBelowAPixelAFrame) {
  Frames(2);
  const ImVec2 end = Drag(list_, ImVec2(0.0F, -66.0F), 30, 0.04);  // 55 px/s
  Touch(Phase::kUp, end, time_);
  Frames(1);
  ASSERT_TRUE(translator_.Flinging());
  const float released = list_scroll_;
  Frames(120);
  EXPECT_FALSE(translator_.Flinging());
  // The speed times the time constant: 55 px/s x 0.325 s, less the bit below the stop speed.
  EXPECT_NEAR(list_scroll_ - released, 55.0F * 0.325F, 2.5F);
}

TEST_F(TouchScrollTest, ATapGoesThroughAFlingAboutToStop) {
  Frames(2);
  const ImVec2 end = Drag(list_, ImVec2(0.0F, -150.0F), 5, 0.01);
  Touch(Phase::kUp, end, time_);
  Frames(100);  // 3000 px/s slows to about 14 px/s
  ASSERT_TRUE(translator_.Flinging());
  Touch(Phase::kDown, list_, time_ + 2.0);
  Frames(2);
  Touch(Phase::kUp, list_, time_ + 2.1);
  Frames();
  EXPECT_EQ(clicks_, 1);
}

TEST_F(TouchScrollTest, ASidewaysDragScrollsTheWideRow) {
  Frames(2);
  const ImVec2 end = Drag(wide_, ImVec2(-100.0F, 0.0F), 5, 0.1);
  Touch(Phase::kUp, end, time_ + 0.5);
  Frames();
  EXPECT_FLOAT_EQ(wide_scroll_, 100.0F);
  EXPECT_FLOAT_EQ(list_scroll_, 0.0F);
}

TEST_F(TouchScrollTest, AFlickFasterThanAFrameStillScrolls) {
  Frames(2);
  Touch(Phase::kDown, list_, 0.0);
  Touch(Phase::kMove, ImVec2(list_.x, list_.y - 60.0F), 0.03);
  Touch(Phase::kUp, ImVec2(list_.x, list_.y - 60.0F), 0.04);
  Frames();
  EXPECT_GT(list_scroll_, 60.0F);
  EXPECT_EQ(clicks_, 0);
}

}  // namespace
}  // namespace dsb::app_ui
