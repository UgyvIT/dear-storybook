#include "demo/ui/Slider.h"

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Width;

// Draws one slider without its label line and stores moves back into its props.
class SliderTest : public ::testing::Test {
 protected:
  SliderTest() : harness_([this] { Draw(); }) {
    props_.label = {};
    props_.showValue = false;
  }

  void Draw() {
    const SliderResult result = Slider("##slider", props_);
    if (result.changed) {
      props_.value = result.value;
      ++changes_;
    }
  }

  // Clicks the track where `fraction` of the range lies: the thumb's centre travels between
  // the track's ends inset by the thumb's radius.
  void ClickAt(float fraction) {
    harness_.Input().Frames(2);
    const dsb::testing::ItemRect track = harness_.LastItem();
    const float thumb = CurrentTheme().metrics.field.sliderThumb;
    const float x = track.min.x + (thumb * 0.5F) + (fraction * (Width(track) - thumb));
    harness_.Input().Click(ImVec2(x, track.Centre().y));
  }

  SliderProps props_;
  int changes_ = 0;
  ComponentHarness harness_;
};

TEST_F(SliderTest, MovesToTheClickedPoint) {
  ClickAt(0.75F);
  EXPECT_NEAR(props_.value, 75.0F, 1.0F);
  EXPECT_EQ(changes_, 1);
}

TEST_F(SliderTest, SnapsToTheStep) {
  props_.step = 25.0F;
  ClickAt(0.6F);
  EXPECT_EQ(props_.value, 50.0F);
}

TEST_F(SliderTest, StaysInTheRangeWhenDraggedPastAnEnd) {
  harness_.Input().Frames(2);
  const dsb::testing::ItemRect track = harness_.LastItem();
  harness_.Input().Drag(track.Centre(), ImVec2(track.max.x + 10.0F, track.Centre().y));
  EXPECT_EQ(props_.value, 100.0F);
}

// Space on the focused track activates it as a click would, but no mouse moves it: the value
// used to jump to wherever the pointer was, the far left here.
TEST_F(SliderTest, KeepsItsValueWhenTheKeyboardActivatesIt) {
  harness_.Input().Frames(2);
  harness_.Input().MoveMouse(ImVec2(0.0F, 0.0F));
  harness_.Input().Tab();
  harness_.Input().Press(ImGuiKey_Space);
  EXPECT_EQ(props_.value, 40.0F);
  EXPECT_EQ(changes_, 0);
}

TEST_F(SliderTest, IgnoresClicksWhenDisabled) {
  props_.disabled = true;
  ClickAt(0.75F);
  EXPECT_EQ(props_.value, 40.0F);
  EXPECT_EQ(changes_, 0);
}

}  // namespace
}  // namespace demo::ui
