#include "touch/drag_owner.h"

#include "dsb/controls/touch_claim.h"

namespace dsb::app_ui {
namespace {

bool Has(ImGuiWindowFlags flags, ImGuiWindowFlags flag) {
  return (static_cast<unsigned>(flags) & static_cast<unsigned>(flag)) != 0U;
}

bool IsScrollbar(ImGuiID id, ImGuiWindow* window) {
  return window != nullptr
         && (id == ImGui::GetWindowScrollbarID(window, ImGuiAxis_X)
             || id == ImGui::GetWindowScrollbarID(window, ImGuiAxis_Y));
}

}  // namespace

ImGuiWindow* ScrollTarget(ImGuiWindow* window, ImGuiAxis axis) {
  for (; window != nullptr; window = window->ParentWindow) {
    const bool scrollable = window->ScrollMax[AxisIndex(axis)] > 0.0F
                            && !Has(window->Flags, ImGuiWindowFlags_NoScrollWithMouse)
                            && !Has(window->Flags, ImGuiWindowFlags_NoMouseInputs);
    if (scrollable) {
      return window;
    }
    if (!Has(window->Flags, ImGuiWindowFlags_ChildWindow)) {
      return nullptr;
    }
  }
  return nullptr;
}

ImGuiWindow* WindowAt(ImVec2 position) {
  ImGuiWindow* window = nullptr;
  ImGuiWindow* under_moving_window = nullptr;
  ImGui::FindHoveredWindowEx(position, false, &window, &under_moving_window);
  // A modal popup blocks what lies outside it, as Dear ImGui blocks the hovered window.
  ImGuiWindow* modal = ImGui::GetTopMostPopupModal();
  if (window != nullptr && modal != nullptr
      && !ImGui::IsWindowWithinBeginStackOf(window->RootWindow, modal)) {
    return nullptr;
  }
  return window;
}

bool ActiveItemKeepsTheDrag() {
  const ImGuiContext& g = *ImGui::GetCurrentContext();
  if (g.ActiveId == 0) {
    return false;
  }
  if (controls::ClaimsTouchDrag(g.ActiveId) || IsScrollbar(g.ActiveId, g.ActiveIdWindow)) {
    return true;
  }
  return ScrollTarget(g.ActiveIdWindow, ImGuiAxis_X) == nullptr
         && ScrollTarget(g.ActiveIdWindow, ImGuiAxis_Y) == nullptr;
}

}  // namespace dsb::app_ui
