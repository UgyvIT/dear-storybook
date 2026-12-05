#include "story_window.h"

#include <algorithm>
#include <cfloat>
#include <initializer_list>

#include <imgui.h>

namespace dsb::harness {
namespace {

// ImGui flags are plain ints; combining them unsigned keeps the bitwise operations defined.
ImGuiWindowFlags Combine(std::initializer_list<ImGuiWindowFlags_> flags) {
  unsigned combined = 0;
  for (const ImGuiWindowFlags_ flag : flags) {
    combined |= static_cast<unsigned>(flag);
  }
  return static_cast<ImGuiWindowFlags>(combined);
}

}  // namespace

void BeginStoryWindow(const CanvasLayout& layout) {
  float window_padding = 0.0F;
  ImGuiWindowFlags flags = 0;
  if (layout.auto_size) {
    flags = Combine({ImGuiWindowFlags_NoTitleBar, ImGuiWindowFlags_NoResize,
                     ImGuiWindowFlags_NoMove, ImGuiWindowFlags_NoSavedSettings,
                     ImGuiWindowFlags_NoBackground, ImGuiWindowFlags_AlwaysAutoResize});
    ImGui::SetNextWindowPos(ImVec2(layout.padding, layout.padding));
    if (layout.container_width) {
      const float width = *layout.container_width;
      ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0.0F), ImVec2(width, FLT_MAX));
    }
  } else {
    flags =
        Combine({ImGuiWindowFlags_NoTitleBar, ImGuiWindowFlags_NoResize, ImGuiWindowFlags_NoMove,
                 ImGuiWindowFlags_NoSavedSettings, ImGuiWindowFlags_NoBackground});
    const auto canvas_width = static_cast<float>(layout.width);
    const float width =
        layout.container_width
            ? std::min(*layout.container_width + (2.0F * layout.padding), canvas_width)
            : canvas_width;
    ImGui::SetNextWindowPos(ImVec2(0.0F, 0.0F));
    ImGui::SetNextWindowSize(ImVec2(width, static_cast<float>(layout.height)));
    window_padding = layout.padding;
  }
  // Read by Begin only, so popups opened by the story get the style's values back.
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(window_padding, window_padding));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0F);
  ImGui::Begin(kStoryWindowName, nullptr, flags);
  ImGui::PopStyleVar(2);
}

void EndStoryWindow() {
  ImGui::End();
}

}  // namespace dsb::harness
