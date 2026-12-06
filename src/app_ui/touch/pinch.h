#pragma once

#include <imgui.h>

namespace dsb::app_ui {

/// What two fingers did in one frame, in window coordinates: their centre moved from `from` to
/// `to`, and their distance grew `scale` times (below 1: they closed).
struct PinchStep {
  ImVec2 start;  ///< Where their centre was when the pinch began, to tell what it is on.
  ImVec2 from;
  ImVec2 to;
  float scale = 1.0F;
};

}  // namespace dsb::app_ui
