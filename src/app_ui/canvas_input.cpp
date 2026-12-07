#include "canvas_input.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include <imgui_internal.h>

namespace dsb::app_ui {
namespace {

// The modifiers as keys, in the order CanvasInput tracks them after the keyboard keys.
constexpr std::array<ImGuiKey, 4> kModifiers{ImGuiMod_Ctrl, ImGuiMod_Shift, ImGuiMod_Alt,
                                             ImGuiMod_Super};

std::string TypedText(const ImGuiIO& io) {
  std::string text;
  for (const ImWchar c : io.InputQueueCharacters) {
    std::array<char, 5> utf8{};
    const int length = ImTextCharToUtf8(utf8.data(), c);
    text.append(utf8.data(), static_cast<std::size_t>(length));
  }
  return text;
}

}  // namespace

harness::FrameInput CanvasInput::Collect(const CanvasTransform& transform, bool hovered,
                                         bool focused) {
  const ImGuiIO& io = ImGui::GetIO();
  harness::FrameInput input{.delta_time = io.DeltaTime};
  // A drag that leaves the canvas keeps reporting the mouse while the canvas has focus.
  if ((hovered || focused) && ImGui::IsMousePosValid(&io.MousePos)) {
    const ImVec2 story = transform.ToStory(io.MousePos);
    input.mouse_inside = true;
    input.mouse_x = story.x;
    input.mouse_y = story.y;
  }
  if (focused) {
    for (std::size_t button = 0; button < input.mouse_down.size(); ++button) {
      input.mouse_down.at(button) = io.MouseDown[button];
    }
    input.wheel_x = io.MouseWheelH;
    input.wheel_y = io.MouseWheel;
    input.text = TypedText(io);
  }
  CollectKeys(focused, input.keys);
  return input;
}

void CanvasInput::CollectKeys(bool focused, std::vector<harness::KeyEvent>& events) {
  std::size_t index = 0;
  const auto track = [&](ImGuiKey key, bool now) {
    if (now != down_.at(index)) {
      events.push_back({.key = key, .down = now});
      down_.at(index) = now;
    }
    ++index;
  };
  for (int key = ImGuiKey_NamedKey_BEGIN; key < ImGuiKey_GamepadStart; ++key) {
    track(static_cast<ImGuiKey>(key), focused && ImGui::IsKeyDown(static_cast<ImGuiKey>(key)));
  }
  const ImGuiIO& io = ImGui::GetIO();
  const std::array<bool, kModifiers.size()> modifiers{io.KeyCtrl, io.KeyShift, io.KeyAlt,
                                                      io.KeySuper};
  for (std::size_t modifier = 0; modifier < kModifiers.size(); ++modifier) {
    track(kModifiers.at(modifier), focused && modifiers.at(modifier));
  }
}

}  // namespace dsb::app_ui
