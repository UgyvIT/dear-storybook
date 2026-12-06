#pragma once

namespace dsb::app_ui {

/// Whether a touch drag that starts on the active item should stay a mouse drag of that item:
/// the item claimed touch drags (controls::ClaimTouchDrag), it is a scrollbar, or nothing under
/// it could scroll anyway (a popup, a colour picker, a window that fits its content). Otherwise
/// the finger scrolls. Between frames, with the context current.
[[nodiscard]] bool ActiveItemKeepsTheDrag();

}  // namespace dsb::app_ui
