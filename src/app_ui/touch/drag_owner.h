#pragma once

#include <cstddef>

#include <imgui.h>
#include <imgui_internal.h>

namespace dsb::app_ui {

/// `axis` as an index into an ImVec2 or a pair: 0 for x, 1 for y.
[[nodiscard]] constexpr std::size_t AxisIndex(ImGuiAxis axis) noexcept {
  return axis == ImGuiAxis_X ? 0U : 1U;
}

/// Whether a touch drag that starts on the active item should stay a mouse drag of that item:
/// the item claimed touch drags (controls::ClaimTouchDrag), it is a scrollbar, or nothing under
/// it could scroll anyway (a popup, a colour picker, a window that fits its content). Otherwise
/// the finger scrolls. Between frames, with the context current.
[[nodiscard]] bool ActiveItemKeepsTheDrag();

/// The window under `position`, a child window when one is there; null when there is none or a
/// modal popup blocks it. From the windows' last frame, whether or not the mouse has been there.
[[nodiscard]] ImGuiWindow* WindowAt(ImVec2 position);

/// The window a finger dragging over `window` scrolls along `axis`: `window`, or the first
/// window it is a child of that scrolls that way, as Dear ImGui passes the mouse wheel on; null
/// when none does.
[[nodiscard]] ImGuiWindow* ScrollTarget(ImGuiWindow* window, ImGuiAxis axis);

}  // namespace dsb::app_ui
