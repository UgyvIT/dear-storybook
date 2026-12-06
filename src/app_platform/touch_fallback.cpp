#include "touch_fallback.h"

#include <cfloat>

#include <imgui.h>

namespace dsb::app_platform {

void TouchMouse::Feed(const TouchEvent& event, ImGuiIO& io) {
  if (event.phase == TouchEvent::Phase::kDown) {
    if (finger_.has_value()) {
      return;  // a second finger: the mouse is taken
    }
    finger_ = event.finger;
  } else if (finger_ != event.finger) {
    return;
  }
  io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
  switch (event.phase) {
    case TouchEvent::Phase::kDown:
      io.AddMousePosEvent(event.x, event.y);
      io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
      break;
    case TouchEvent::Phase::kMove:
      io.AddMousePosEvent(event.x, event.y);
      break;
    case TouchEvent::Phase::kUp:
      io.AddMousePosEvent(event.x, event.y);
      io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
      // Dear ImGui applies this a frame after the release, which clicks where the finger was.
      io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
      finger_.reset();
      break;
    case TouchEvent::Phase::kCancel:
      io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
      io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
      finger_.reset();
      break;
  }
}

}  // namespace dsb::app_platform
