#include "touch/touch_translator.h"

#include <cstdint>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/controls/touch_claim.h"

#include "support/imgui_fixture.h"

namespace dsb::app_ui {
namespace {

using Phase = TouchPoint::Phase;

// Enough frames for Dear ImGui to apply what a touch queued: one change of each kind per frame,
// and a touch press a frame after its position.
constexpr int kSettle = 5;

ImVec2 Centre(ImVec2 min, ImVec2 max) {
  return {(min.x + max.x) * 0.5F, (min.y + max.y) * 0.5F};
}

// A window with a button and a slider that claims touch drags; tall content makes it scroll.
class TouchTranslatorTest : public ::testing::Test {
 protected:
  void Frames(int count = kSettle) {
    fixture_.Frames(
        [this] {
          translator_.Update(fixture_.IO());
          Draw();
        },
        count);
  }

  void Touch(Phase phase, ImVec2 at, std::int64_t finger = 1) {
    translator_.OnTouch({.phase = phase, .finger = finger, .x = at.x, .y = at.y});
  }

  // A finger that goes down at `at`, stays until ImGui has seen it, and moves by `by`.
  void PressAndMove(ImVec2 at, ImVec2 by) {
    Touch(Phase::kDown, at);
    Frames();
    Touch(Phase::kMove, ImVec2(at.x + by.x, at.y + by.y));
    Frames();
  }

  void Draw() {
    ImGui::SetNextWindowPos(ImVec2(0.0F, 0.0F));
    ImGui::SetNextWindowSize(ImVec2(400.0F, 300.0F));
    ImGui::Begin("Scene", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
    if (ImGui::Button("Tap me", ImVec2(120.0F, 40.0F))) {
      ++clicks_;
    }
    button_ = Centre(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    ImGui::SetNextItemWidth(300.0F);
    ImGui::SliderFloat("##slider", &value_, 0.0F, 100.0F);
    controls::ClaimTouchDrag();
    slider_min_ = ImGui::GetItemRectMin();
    slider_max_ = ImGui::GetItemRectMax();
    if (tall_) {
      ImGui::Dummy(ImVec2(10.0F, 1000.0F));
    }
    ImGui::End();
  }

  dsb::testing::ImGuiFixture fixture_{400, 300};
  TouchTranslator translator_;
  int clicks_ = 0;
  float value_ = 50.0F;
  bool tall_ = true;
  ImVec2 button_;
  ImVec2 slider_min_;
  ImVec2 slider_max_;
};

TEST_F(TouchTranslatorTest, ATapClicksAndLeavesNothingHovered) {
  Frames(2);
  Touch(Phase::kDown, button_);
  Frames();
  EXPECT_EQ(fixture_.IO().MouseSource, ImGuiMouseSource_TouchScreen);
  Touch(Phase::kUp, button_);
  Frames();
  EXPECT_EQ(clicks_, 1);
  EXPECT_FALSE(ImGui::IsMousePosValid());
  EXPECT_FALSE(translator_.Busy());
}

TEST_F(TouchTranslatorTest, AFingerThatMovesWithinTheSlopStillTaps) {
  Frames(2);
  PressAndMove(button_, ImVec2(4.0F, 3.0F));
  Touch(Phase::kUp, ImVec2(button_.x + 4.0F, button_.y + 3.0F));
  Frames();
  EXPECT_EQ(clicks_, 1);
  EXPECT_FALSE(translator_.Scrolling());
}

TEST_F(TouchTranslatorTest, ADragThatStartsOnAButtonScrollsInsteadOfClicking) {
  Frames(2);
  PressAndMove(button_, ImVec2(0.0F, 30.0F));
  EXPECT_TRUE(translator_.Scrolling());
  EXPECT_TRUE(translator_.Busy());
  Touch(Phase::kUp, ImVec2(button_.x, button_.y + 30.0F));
  Frames();
  EXPECT_EQ(clicks_, 0);
  EXPECT_FALSE(translator_.Scrolling());
  EXPECT_FALSE(ImGui::IsMousePosValid());
}

TEST_F(TouchTranslatorTest, ASwipeFasterThanAFrameClicksNothing) {
  Frames(2);
  Touch(Phase::kDown, button_);
  Touch(Phase::kMove, ImVec2(button_.x, button_.y + 40.0F));
  Touch(Phase::kUp, ImVec2(button_.x, button_.y + 40.0F));
  Frames(2 * kSettle);
  EXPECT_EQ(clicks_, 0);
}

TEST_F(TouchTranslatorTest, ADragOnASliderThatClaimsItMovesTheSlider) {
  Frames(2);
  const ImVec2 start(slider_min_.x + 30.0F, Centre(slider_min_, slider_max_).y);
  Touch(Phase::kDown, start);
  Frames();
  const float pressed = value_;
  Touch(Phase::kMove, ImVec2(start.x + 150.0F, start.y));
  Frames();
  EXPECT_FALSE(translator_.Scrolling());
  EXPECT_GT(value_, pressed + 30.0F);
  Touch(Phase::kUp, ImVec2(start.x + 150.0F, start.y));
  Frames();
  EXPECT_FALSE(ImGui::IsMousePosValid());
}

TEST_F(TouchTranslatorTest, ADragInAWindowThatCannotScrollStaysAMouseDrag) {
  tall_ = false;
  Frames(2);
  PressAndMove(button_, ImVec2(0.0F, 30.0F));
  EXPECT_FALSE(translator_.Scrolling());
  // As with a mouse: back on the button, the release clicks.
  Touch(Phase::kMove, button_);
  Touch(Phase::kUp, button_);
  Frames();
  EXPECT_EQ(clicks_, 1);
}

TEST_F(TouchTranslatorTest, ASecondFingerEndsThePressWithoutAClick) {
  Frames(2);
  Touch(Phase::kDown, button_, 1);
  Frames();
  Touch(Phase::kDown, ImVec2(button_.x + 60.0F, button_.y + 60.0F), 2);
  Frames(1);
  EXPECT_TRUE(translator_.TwoFingers());
  Touch(Phase::kUp, button_, 1);
  Touch(Phase::kUp, ImVec2(button_.x + 60.0F, button_.y + 60.0F), 2);
  Frames();
  EXPECT_FALSE(translator_.TwoFingers());
  EXPECT_EQ(clicks_, 0);
}

TEST_F(TouchTranslatorTest, TwoFingersReportHowTheyPinchEachFrame) {
  Frames(2);
  Touch(Phase::kDown, ImVec2(100.0F, 100.0F), 1);
  Touch(Phase::kDown, ImVec2(200.0F, 100.0F), 2);
  Frames(1);
  EXPECT_FALSE(translator_.Pinch().has_value());  // the pinch begins: nothing moved yet
  // Apart to twice the distance, the centre 10 px lower.
  Touch(Phase::kMove, ImVec2(50.0F, 110.0F), 1);
  Touch(Phase::kMove, ImVec2(250.0F, 110.0F), 2);
  Frames(1);
  const PinchStep step = translator_.Pinch().value_or(PinchStep{});
  EXPECT_FLOAT_EQ(step.scale, 2.0F);  // 1 without a step
  EXPECT_FLOAT_EQ(step.from.y, 100.0F);
  EXPECT_FLOAT_EQ(step.to.y, 110.0F);
  EXPECT_FLOAT_EQ(step.start.x, 150.0F);
  Frames(1);
  EXPECT_FALSE(translator_.Pinch().has_value());  // still: no step
  EXPECT_EQ(clicks_, 0);
}

TEST_F(TouchTranslatorTest, APinchEndsWhenAFingerLifts) {
  Frames(2);
  Touch(Phase::kDown, ImVec2(100.0F, 100.0F), 1);
  Touch(Phase::kDown, ImVec2(200.0F, 100.0F), 2);
  Frames(1);
  Touch(Phase::kUp, ImVec2(200.0F, 100.0F), 2);
  Touch(Phase::kMove, ImVec2(80.0F, 100.0F), 1);
  Frames(1);
  EXPECT_FALSE(translator_.Pinch().has_value());
}

// Of three fingers the first lifts: the other two pinch on from where they are, without a jump
// from the old pair's centre to theirs.
TEST_F(TouchTranslatorTest, AnotherPairPinchesOnWithoutAJump) {
  Frames(2);
  Touch(Phase::kDown, ImVec2(100.0F, 100.0F), 1);
  Touch(Phase::kDown, ImVec2(200.0F, 100.0F), 2);
  Touch(Phase::kDown, ImVec2(200.0F, 200.0F), 3);
  Frames(1);
  Touch(Phase::kUp, ImVec2(100.0F, 100.0F), 1);
  Frames(1);
  EXPECT_FALSE(translator_.Pinch().has_value());   // the pair of 2 and 3 begins
  Touch(Phase::kMove, ImVec2(200.0F, 250.0F), 3);  // 100 px apart, now 150
  Frames(1);
  const PinchStep step = translator_.Pinch().value_or(PinchStep{});
  EXPECT_FLOAT_EQ(step.scale, 1.5F);
  EXPECT_FLOAT_EQ(step.from.y, 150.0F);
  EXPECT_FLOAT_EQ(step.to.y, 175.0F);
}

// A second finger while the first scrolls: a pinch, and the content is no longer hovered.
TEST_F(TouchTranslatorTest, ASecondFingerTurnsAScrollIntoAPinch) {
  Frames(2);
  PressAndMove(button_, ImVec2(0.0F, 30.0F));
  ASSERT_TRUE(translator_.Scrolling());
  ASSERT_TRUE(ImGui::IsMousePosValid());
  const ImVec2 second(button_.x + 100.0F, button_.y + 100.0F);
  Touch(Phase::kDown, second, 2);
  Frames();
  EXPECT_TRUE(translator_.TwoFingers());
  EXPECT_FALSE(translator_.Scrolling());
  EXPECT_FALSE(ImGui::IsMousePosValid());
  Touch(Phase::kUp, ImVec2(button_.x, button_.y + 30.0F), 1);
  Touch(Phase::kUp, second, 2);
  Frames();
  EXPECT_EQ(clicks_, 0);
}

TEST_F(TouchTranslatorTest, ACancelledTouchClicksNothing) {
  Frames(2);
  Touch(Phase::kDown, button_);
  Frames();
  Touch(Phase::kCancel, button_);
  Frames();
  EXPECT_EQ(clicks_, 0);
  EXPECT_FALSE(fixture_.IO().MouseDown[ImGuiMouseButton_Left]);
}

}  // namespace
}  // namespace dsb::app_ui
