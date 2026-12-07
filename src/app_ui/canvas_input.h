#pragma once

#include <array>
#include <vector>

#include <imgui.h>

#include "dsb/harness/frame_input.h"

namespace dsb::app_ui {

/// Where the story image sits on screen: the screen position of story pixel (0, 0) and how
/// many screen pixels one story pixel covers.
struct CanvasTransform {
  ImVec2 origin{};
  float zoom = 1.0F;

  [[nodiscard]] ImVec2 ToStory(ImVec2 screen) const noexcept {
    return {(screen.x - origin.x) / zoom, (screen.y - origin.y) / zoom};
  }
  [[nodiscard]] ImVec2 ToScreen(ImVec2 story) const noexcept {
    return {origin.x + (story.x * zoom), origin.y + (story.y * zoom)};
  }
};

/// Turns the workbench's input into the story's, one frame at a time. While the canvas is
/// hovered the story sees the mouse move, so hover effects work without a click; while the
/// canvas has input focus it also receives the buttons, the wheel, the keys and the typed text,
/// so its widgets can be used as in the real application. Losing focus releases every key and
/// button the story still holds, so nothing sticks.
class CanvasInput {
 public:
  /// This frame's input for the story, read from the current ImGui context.
  [[nodiscard]] harness::FrameInput Collect(const CanvasTransform& transform, bool hovered,
                                            bool focused);

  /// Appends the release of every key the story still holds, for a frame without Collect: the
  /// story steps on unseen, and would otherwise keep them down.
  void ReleaseKeys(std::vector<harness::KeyEvent>& events) { CollectKeys(false, events); }

 private:
  // The keyboard keys (Tab .. the last key before the gamepad) and the four modifiers.
  static constexpr int kKeyboardKeys = ImGuiKey_GamepadStart - ImGuiKey_NamedKey_BEGIN;
  static constexpr int kTrackedKeys = kKeyboardKeys + 4;

  void CollectKeys(bool focused, std::vector<harness::KeyEvent>& events);

  std::array<bool, kTrackedKeys> down_{};
};

}  // namespace dsb::app_ui
