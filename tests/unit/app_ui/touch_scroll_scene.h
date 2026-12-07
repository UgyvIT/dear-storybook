#pragma once

#include <format>
#include <optional>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/imgui_fixture.h"
#include "touch/touch_translator.h"

namespace dsb::app_ui {

using Phase = TouchPoint::Phase;

inline constexpr int kSettle = 5;  // frames for Dear ImGui to apply what a touch queued
inline constexpr int kRows = 200;  // buttons in the list, 100 px each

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
    if (jump_list_to_) {  // as the keyboard or the program scrolls it
      ImGui::SetScrollY(*jump_list_to_);
      jump_list_to_.reset();
    }
    for (int row = 0; row < kRows; ++row) {
      if (ImGui::Button(std::format("Row {}", row).c_str(), ImVec2(280.0F, 96.0F))) {
        ++clicks_;
      }
      if (ImGui::IsItemActivated()) {
        ++presses_;  // what a tab or a slider already acts on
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
    if (modal_) {
      // A dialog in the corner, which blocks everything else as a modal popup does.
      ImGui::OpenPopup("dialog");
      ImGui::SetNextWindowPos(ImVec2(350.0F, 250.0F));
      ImGui::SetNextWindowSize(ImVec2(40.0F, 40.0F));
      if (ImGui::BeginPopupModal("dialog", nullptr, ImGuiWindowFlags_NoDecoration)) {
        ImGui::EndPopup();
      }
    }
  }

  static ImVec2 Centre() {
    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    return {(min.x + max.x) * 0.5F, (min.y + max.y) * 0.5F};
  }

  dsb::testing::ImGuiFixture fixture_{400, 300};
  TouchTranslator translator_;
  double time_ = 0.0;
  bool modal_ = false;
  std::optional<float> jump_list_to_;  ///< Scrolls the list there in the next frame.
  int clicks_ = 0;
  int presses_ = 0;
  ImVec2 list_;
  ImVec2 short_;
  ImVec2 wide_;
  float short_scroll_ = 0.0F;
  float short_max_ = 0.0F;
  float list_scroll_ = 0.0F;
  float wide_scroll_ = 0.0F;
  float scene_scroll_ = 0.0F;
};

}  // namespace dsb::app_ui
