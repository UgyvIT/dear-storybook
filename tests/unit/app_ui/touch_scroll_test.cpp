#include <cmath>
#include <cstdint>
#include <format>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/imgui_fixture.h"
#include "touch/touch_translator.h"

namespace dsb::app_ui {
namespace {

using Phase = TouchPoint::Phase;

constexpr int kSettle = 5;  // frames for Dear ImGui to apply what a touch queued
constexpr int kRows = 200;  // buttons in the list, 100 px each

// A window that fits its content, with a tall list of buttons and a wide row, both scrolling.
class TouchScrollTest : public ::testing::Test {
 protected:
  void Frames(int count = kSettle) {
    fixture_.Frames(
        [this] {
          translator_.Update(fixture_.IO());
          Draw();
        },
        count);
  }

  void Touch(Phase phase, ImVec2 at, double time) {
    translator_.OnTouch({.phase = phase, .finger = 1, .x = at.x, .y = at.y, .time = time});
  }

  // A finger that goes down at `from`, waits until ImGui has seen it, then moves by `by` in
  // `steps` moves `interval` seconds apart, a frame after each. Returns where it ends.
  ImVec2 Drag(ImVec2 from, ImVec2 by, int steps, double interval) {
    Touch(Phase::kDown, from, 0.0);
    Frames();
    ImVec2 at = from;
    for (int step = 1; step <= steps; ++step) {
      const float done = static_cast<float>(step) / static_cast<float>(steps);
      at = ImVec2(from.x + (by.x * done), from.y + (by.y * done));
      Touch(Phase::kMove, at, 1.0 + (interval * step));
      Frames(1);
    }
    time_ = 1.0 + (interval * steps);
    return at;
  }

  void Draw() {
    ImGui::SetNextWindowPos(ImVec2(0.0F, 0.0F));
    ImGui::SetNextWindowSize(ImVec2(400.0F, 300.0F));
    ImGui::Begin("Scene", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
    ImGui::BeginChild("list", ImVec2(300.0F, 200.0F));
    for (int row = 0; row < kRows; ++row) {
      if (ImGui::Button(std::format("Row {}", row).c_str(), ImVec2(280.0F, 96.0F))) {
        ++clicks_;
      }
    }
    list_scroll_ = ImGui::GetScrollY();
    ImGui::EndChild();
    list_ = Centre();
    // Beside it, a short list whose end lies between two pixels, as with the padding of a
    // display scaled by 2.625.
    ImGui::SameLine();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0F, 0.25F));
    ImGui::BeginChild("short", ImVec2(80.0F, 100.0F), ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleVar();
    ImGui::Dummy(ImVec2(60.0F, 400.0F));
    short_scroll_ = ImGui::GetScrollY();
    short_max_ = ImGui::GetScrollMaxY();
    ImGui::EndChild();
    short_ = Centre();
    ImGui::BeginChild("wide", ImVec2(300.0F, 60.0F), ImGuiChildFlags_None,
                      ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::Dummy(ImVec2(3000.0F, 10.0F));
    wide_scroll_ = ImGui::GetScrollX();
    ImGui::EndChild();
    wide_ = Centre();
    scene_scroll_ = ImGui::GetScrollY();
    ImGui::End();
  }

  static ImVec2 Centre() {
    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    return {(min.x + max.x) * 0.5F, (min.y + max.y) * 0.5F};
  }

  dsb::testing::ImGuiFixture fixture_{400, 300};
  TouchTranslator translator_;
  double time_ = 0.0;
  int clicks_ = 0;
  ImVec2 list_;
  ImVec2 short_;
  ImVec2 wide_;
  float short_scroll_ = 0.0F;
  float short_max_ = 0.0F;
  float list_scroll_ = 0.0F;
  float wide_scroll_ = 0.0F;
  float scene_scroll_ = 0.0F;
};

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

TEST_F(TouchScrollTest, ATouchStopsAFlingAndDoesNotTap) {
  Frames(2);
  const ImVec2 end = Drag(list_, ImVec2(0.0F, -150.0F), 5, 0.01);
  Touch(Phase::kUp, end, time_);
  Frames(3);
  ASSERT_TRUE(translator_.Flinging());
  Touch(Phase::kDown, list_, time_ + 0.1);
  Frames(1);
  EXPECT_FALSE(translator_.Flinging());
  const float caught = list_scroll_;
  Touch(Phase::kUp, list_, time_ + 0.2);
  Frames();
  EXPECT_FLOAT_EQ(list_scroll_, caught);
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
