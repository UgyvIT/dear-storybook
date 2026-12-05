#pragma once

#include <functional>
#include <string_view>

#include <imgui.h>

#include "support/imgui_fixture.h"

namespace dsb::testing {

/// `key` with Ctrl held, for ScriptedInput::Press. ImGui chords are plain ints, hence the casts.
[[nodiscard]] constexpr ImGuiKeyChord WithCtrl(ImGuiKey key) noexcept {
  return static_cast<ImGuiKeyChord>(static_cast<unsigned>(ImGuiMod_Ctrl)
                                    | static_cast<unsigned>(key));
}

/// `key` with Shift held.
[[nodiscard]] constexpr ImGuiKeyChord WithShift(ImGuiKey key) noexcept {
  return static_cast<ImGuiKeyChord>(static_cast<unsigned>(ImGuiMod_Shift)
                                    | static_cast<unsigned>(key));
}

/// `key` with Ctrl and Shift held.
[[nodiscard]] constexpr ImGuiKeyChord WithCtrlShift(ImGuiKey key) noexcept {
  return static_cast<ImGuiKeyChord>(static_cast<unsigned>(WithCtrl(key))
                                    | static_cast<unsigned>(ImGuiMod_Shift));
}

/// `key` with Alt held.
[[nodiscard]] constexpr ImGuiKeyChord WithAlt(ImGuiKey key) noexcept {
  return static_cast<ImGuiKeyChord>(static_cast<unsigned>(ImGuiMod_Alt)
                                    | static_cast<unsigned>(key));
}

/// A screen rectangle of an item.
struct ItemRect {
  ImVec2 min;
  ImVec2 max;

  [[nodiscard]] ImVec2 Centre() const { return {(min.x + max.x) * 0.5F, (min.y + max.y) * 0.5F}; }
};

/// Drives an ImGuiFixture the way a user would. Every step queues input and runs frames, so
/// ImGui sees a press and its release in separate frames, as with a real device. Keyboard
/// navigation is on: tests reach widgets with Tab, in submission order, as a keyboard user
/// does, and find an item's rectangle by focusing it.
class ScriptedInput {
 public:
  /// `draw` is called between NewFrame and Render in every frame.
  ScriptedInput(ImGuiFixture& fixture, std::function<void()> draw);

  /// Runs frames without new input.
  void Frames(int count = 1);
  /// Presses and releases Tab `count` times.
  void Tab(int count = 1);
  /// Presses and releases a key with its modifiers (WithCtrl(ImGuiKey_A)).
  void Press(ImGuiKeyChord chord);
  /// Types text into the focused text field.
  void Type(std::string_view text);
  void MoveMouse(ImVec2 position);
  void Click(ImVec2 position);
  /// Presses the left button at `from`, moves to `to` in a few steps and releases it there.
  void Drag(ImVec2 from, ImVec2 to);

  /// The item that has keyboard focus. Without one, the test fails and the rect is empty.
  [[nodiscard]] ItemRect FocusedRect() const;
  /// Whether a text field (or a slider in text mode) is being edited.
  [[nodiscard]] bool IsEditingText() const;

 private:
  ImGuiFixture* fixture_;
  std::function<void()> draw_;
};

}  // namespace dsb::testing
