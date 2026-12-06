#include "touch/drag_owner.h"

#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/controls/touch_claim.h"

namespace dsb::app_ui {
namespace {

bool Has(ImGuiWindowFlags flags, ImGuiWindowFlags flag) {
  return (static_cast<unsigned>(flags) & static_cast<unsigned>(flag)) != 0U;
}

// Whether the mouse wheel over `window` scrolls something: the window, or one of the windows it
// is a child of, as Dear ImGui passes the wheel on to the parent of a child that cannot scroll.
bool CanScroll(const ImGuiWindow* window) {
  for (; window != nullptr; window = window->ParentWindow) {
    const bool scrollable = window->ScrollMax.x > 0.0F || window->ScrollMax.y > 0.0F;
    if (scrollable && !Has(window->Flags, ImGuiWindowFlags_NoScrollWithMouse)) {
      return true;
    }
    if (!Has(window->Flags, ImGuiWindowFlags_ChildWindow)) {
      return false;
    }
  }
  return false;
}

bool IsScrollbar(ImGuiID id, ImGuiWindow* window) {
  return window != nullptr
         && (id == ImGui::GetWindowScrollbarID(window, ImGuiAxis_X)
             || id == ImGui::GetWindowScrollbarID(window, ImGuiAxis_Y));
}

}  // namespace

bool ActiveItemKeepsTheDrag() {
  const ImGuiContext& g = *ImGui::GetCurrentContext();
  if (g.ActiveId == 0) {
    return false;
  }
  return controls::ClaimsTouchDrag(g.ActiveId) || IsScrollbar(g.ActiveId, g.ActiveIdWindow)
         || !CanScroll(g.ActiveIdWindow);
}

}  // namespace dsb::app_ui
