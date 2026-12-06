#include "touch/touch_translator.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

#include <imgui_internal.h>

#include "touch/drag_owner.h"

namespace dsb::app_ui {
namespace {

using Phase = TouchPoint::Phase;

void MouseAt(ImGuiIO& io, ImVec2 position) {
  io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
  io.AddMousePosEvent(position.x, position.y);
}

void Button(ImGuiIO& io, bool down) {
  io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
  io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
}

// The mouse leaves the window. Dear ImGui applies one change of each kind per frame, so after
// a release this comes a frame later: the release still clicks where the finger was.
void Leave(ImGuiIO& io) {
  MouseAt(io, ImVec2(-FLT_MAX, -FLT_MAX));
}

// Releases the button where nothing can be clicked: the press ends without a click.
void CancelPress(ImGuiIO& io) {
  Leave(io);
  Button(io, false);
}

}  // namespace

void TouchTranslator::Update(ImGuiIO& io) {
  for (const TouchPoint& point : queue_) {
    switch (point.phase) {
      case Phase::kDown:
        Down(point, io);
        break;
      case Phase::kMove:
        Move(point, io);
        break;
      case Phase::kUp:
      case Phase::kCancel:
        Lift(point, io);
        break;
    }
  }
  queue_.clear();
  Decide(io);
}

bool TouchTranslator::Busy() const {
  const ImGuiContext* context = ImGui::GetCurrentContext();
  return !queue_.empty() || gesture_ != Gesture::kNone
         || (context != nullptr && !context->InputEventsQueue.empty());
}

void TouchTranslator::Down(const TouchPoint& point, ImGuiIO& io) {
  fingers_.push_back(point.finger);
  if (gesture_ == Gesture::kNone) {
    gesture_ = Gesture::kPress;
    primary_ = point.finger;
    origin_ = last_ = ImVec2(point.x, point.y);
    past_slop_ = false;
    MouseAt(io, origin_);
    Button(io, true);
    return;
  }
  // Another finger: a pinch, and whatever the first one pressed must not click.
  if (gesture_ == Gesture::kPress || gesture_ == Gesture::kDrag) {
    CancelPress(io);
  } else if (gesture_ == Gesture::kScroll) {
    Leave(io);
  }
  gesture_ = Gesture::kPinch;
}

void TouchTranslator::Move(const TouchPoint& point, ImGuiIO& io) {
  if (point.finger != primary_ || gesture_ == Gesture::kPinch || gesture_ == Gesture::kNone) {
    return;
  }
  last_ = ImVec2(point.x, point.y);
  if (gesture_ == Gesture::kPress && !past_slop_) {
    past_slop_ = std::hypot(last_.x - origin_.x, last_.y - origin_.y) > config_.slop;
    if (!past_slop_) {
      MouseAt(io, last_);  // a finger is never quite still
    }
  } else if (gesture_ == Gesture::kDrag) {
    MouseAt(io, last_);
  }
}

void TouchTranslator::Lift(const TouchPoint& point, ImGuiIO& io) {
  std::erase(fingers_, point.finger);
  if (gesture_ == Gesture::kPinch) {
    if (fingers_.empty()) {
      gesture_ = Gesture::kNone;
    }
    return;
  }
  if (point.finger != primary_ || gesture_ == Gesture::kNone) {
    return;
  }
  const bool taps = gesture_ == Gesture::kPress && !past_slop_;
  const bool lifts = point.phase == Phase::kUp && (taps || gesture_ == Gesture::kDrag);
  if (lifts) {
    MouseAt(io, ImVec2(point.x, point.y));
    Button(io, false);
    Leave(io);
  } else if (gesture_ == Gesture::kScroll) {
    Leave(io);  // the press ended when the scroll began
  } else {
    CancelPress(io);  // cancelled, or a swipe faster than a frame: no click
  }
  gesture_ = Gesture::kNone;
}

void TouchTranslator::Decide(ImGuiIO& io) {
  // Dear ImGui has seen the press once the button has been down for a whole frame: the item it
  // landed on is active by now.
  const bool seen =
      io.MouseDown[ImGuiMouseButton_Left] && io.MouseDownDuration[ImGuiMouseButton_Left] > 0.0F;
  if (gesture_ != Gesture::kPress || !past_slop_ || !seen) {
    return;
  }
  if (ActiveItemKeepsTheDrag()) {
    gesture_ = Gesture::kDrag;
    MouseAt(io, last_);
    return;
  }
  gesture_ = Gesture::kScroll;
  CancelPress(io);
  MouseAt(io, last_);  // over the content that scrolls
}

}  // namespace dsb::app_ui
