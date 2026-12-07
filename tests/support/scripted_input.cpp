#include "support/scripted_input.h"

#include <array>
#include <functional>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>
#include <imgui_internal.h>

namespace dsb::testing {
namespace {

constexpr int kDragSteps = 4;

constexpr std::array<std::pair<ImGuiKeyChord, ImGuiKey>, 4> kModifiers{{
    {ImGuiMod_Ctrl, ImGuiMod_Ctrl},
    {ImGuiMod_Shift, ImGuiMod_Shift},
    {ImGuiMod_Alt, ImGuiMod_Alt},
    {ImGuiMod_Super, ImGuiMod_Super},
}};

void SetModifiers(ImGuiIO& io, ImGuiKeyChord chord, bool down) {
  for (const auto& [flag, key] : kModifiers) {
    if ((static_cast<unsigned>(chord) & static_cast<unsigned>(flag)) != 0U) {
      io.AddKeyEvent(key, down);
    }
  }
}

}  // namespace

ScriptedInput::ScriptedInput(ImGuiFixture& fixture, std::function<void()> draw)
    : fixture_(&fixture), draw_(std::move(draw)) {
  ImGuiIO& io = fixture_->IO();
  io.ConfigFlags = static_cast<ImGuiConfigFlags>(static_cast<unsigned>(io.ConfigFlags)
                                                 | ImGuiConfigFlags_NavEnableKeyboard);
}

void ScriptedInput::Frames(int count) {
  fixture_->Frames(draw_, count);
}

void ScriptedInput::Tab(int count) {
  for (int i = 0; i < count; ++i) {
    Press(ImGuiKey_Tab);
  }
}

void ScriptedInput::Press(ImGuiKeyChord chord) {
  ImGuiIO& io = fixture_->IO();
  const auto key =
      static_cast<ImGuiKey>(static_cast<unsigned>(chord) & ~static_cast<unsigned>(ImGuiMod_Mask_));
  SetModifiers(io, chord, true);
  io.AddKeyEvent(key, true);
  Frames();
  io.AddKeyEvent(key, false);
  SetModifiers(io, chord, false);
  Frames();
}

void ScriptedInput::Type(std::string_view text) {
  fixture_->IO().AddInputCharactersUTF8(std::string(text).c_str());
  Frames();
}

void ScriptedInput::MoveMouse(ImVec2 position) {
  fixture_->IO().AddMousePosEvent(position.x, position.y);
  Frames();
}

void ScriptedInput::Click(ImVec2 position) {
  MoveMouse(position);
  fixture_->IO().AddMouseButtonEvent(ImGuiMouseButton_Left, true);
  Frames();
  fixture_->IO().AddMouseButtonEvent(ImGuiMouseButton_Left, false);
  Frames();
}

void ScriptedInput::Drag(ImVec2 from, ImVec2 to) {
  MoveMouse(from);
  fixture_->IO().AddMouseButtonEvent(ImGuiMouseButton_Left, true);
  Frames();
  for (int step = 1; step <= kDragSteps; ++step) {
    const float t = static_cast<float>(step) / static_cast<float>(kDragSteps);
    MoveMouse(ImVec2(from.x + ((to.x - from.x) * t), from.y + ((to.y - from.y) * t)));
  }
  fixture_->IO().AddMouseButtonEvent(ImGuiMouseButton_Left, false);
  Frames();
}

ItemRect ScriptedInput::FocusedRect() const {
  const ImGuiContext& g = fixture_->Context();
  if (g.NavWindow == nullptr || g.NavId == 0) {
    ADD_FAILURE() << "No item has keyboard focus";
    return {};
  }
  const ImRect rect =
      ImGui::WindowRectRelToAbs(g.NavWindow, g.NavWindow->NavRectRel[static_cast<int>(g.NavLayer)]);
  return ItemRect{.min = rect.Min, .max = rect.Max};
}

bool ScriptedInput::IsEditingText() const {
  return fixture_->IO().WantTextInput;
}

}  // namespace dsb::testing
