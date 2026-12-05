#include "canvas_input.h"

#include <algorithm>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/scripted_input.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::ScriptedInput;
using testing::UiHarness;

TEST(CanvasTransform, MapsBetweenScreenAndStoryPixels) {
  const CanvasTransform transform{.origin = ImVec2(100.0F, 40.0F), .zoom = 2.0F};
  const ImVec2 story = transform.ToStory(ImVec2(130.0F, 60.0F));
  EXPECT_EQ(story.x, 15.0F);
  EXPECT_EQ(story.y, 10.0F);
  const ImVec2 back = transform.ToScreen(story);
  EXPECT_EQ(back.x, 130.0F);
  EXPECT_EQ(back.y, 60.0F);
}

// Runs a CanvasInput every frame and keeps what it produced.
class CanvasInputTest : public ::testing::Test {
 protected:
  CanvasInputTest()
      : input_(ui_.Fixture(), [this] {
          last_ = canvas_.Collect(transform_, hovered_, focused_);
          keys_.insert(keys_.end(), last_.keys.begin(), last_.keys.end());
        }) {
    input_.Frames(1);
  }

  [[nodiscard]] bool Saw(ImGuiKey key, bool down) const {
    return std::ranges::find(keys_, harness::KeyEvent{.key = key, .down = down}) != keys_.end();
  }

  UiHarness ui_;
  CanvasInput canvas_;
  CanvasTransform transform_{.origin = ImVec2(20.0F, 20.0F), .zoom = 2.0F};
  bool hovered_ = false;
  bool focused_ = false;
  harness::FrameInput last_;
  std::vector<harness::KeyEvent> keys_;
  ScriptedInput input_;
};

TEST_F(CanvasInputTest, ShowsTheMouseToTheStoryWhileHovered) {
  hovered_ = true;
  input_.MoveMouse(ImVec2(60.0F, 40.0F));
  EXPECT_TRUE(last_.mouse_inside);
  EXPECT_EQ(last_.mouse_x, 20.0F);
  EXPECT_EQ(last_.mouse_y, 10.0F);
}

TEST_F(CanvasInputTest, KeepsButtonsAndKeysFromTheStoryWithoutFocus) {
  hovered_ = true;
  input_.Click(ImVec2(60.0F, 40.0F));
  input_.Press(ImGuiKey_A);
  EXPECT_TRUE(keys_.empty());
  EXPECT_FALSE(last_.mouse_down[0]);
}

TEST_F(CanvasInputTest, ForwardsKeysAndTextWithFocus) {
  focused_ = true;
  input_.Press(ImGuiKey_A);
  EXPECT_TRUE(Saw(ImGuiKey_A, true));
  EXPECT_TRUE(Saw(ImGuiKey_A, false));
  ui_.Fixture().IO().AddInputCharactersUTF8("é!");
  input_.Frames(1);
  EXPECT_EQ(last_.text, "é!");
}

TEST_F(CanvasInputTest, ForwardsModifiersAsKeys) {
  focused_ = true;
  input_.Press(dsb::testing::WithCtrl(ImGuiKey_S));
  EXPECT_TRUE(Saw(ImGuiMod_Ctrl, true));
  EXPECT_TRUE(Saw(ImGuiKey_S, true));
}

TEST_F(CanvasInputTest, ReleasesHeldKeysWhenFocusIsLost) {
  focused_ = true;
  ui_.Fixture().IO().AddKeyEvent(ImGuiKey_LeftArrow, true);
  input_.Frames(1);
  ASSERT_TRUE(Saw(ImGuiKey_LeftArrow, true));
  focused_ = false;
  input_.Frames(1);
  EXPECT_TRUE(Saw(ImGuiKey_LeftArrow, false));
}

TEST_F(CanvasInputTest, ForwardsButtonsAndWheelWithFocus) {
  focused_ = true;
  ui_.Fixture().IO().AddMousePosEvent(40.0F, 40.0F);
  ui_.Fixture().IO().AddMouseButtonEvent(0, true);
  input_.Frames(1);
  EXPECT_TRUE(last_.mouse_down[0]);
  // ImGui trickles input: a wheel event queued with a press would wait a frame anyway.
  ui_.Fixture().IO().AddMouseWheelEvent(0.0F, -1.0F);
  input_.Frames(1);
  EXPECT_EQ(last_.wheel_y, -1.0F);
}

}  // namespace
}  // namespace dsb::app_ui
