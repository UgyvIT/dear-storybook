#include "touch/touch_translator.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <optional>
#include <utility>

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
  scroll_.Update(io.DeltaTime);
  pinch_step_ = StepPinch();
}

std::optional<PinchStep> TouchTranslator::StepPinch() {
  if (gesture_ != Gesture::kPinch || fingers_.size() < 2) {
    pinch_.reset();
    return std::nullopt;
  }
  const Finger& first = fingers_[0];
  const Finger& second = fingers_[1];
  const PinchPair now{
      .first = first.id,
      .second = second.id,
      .centre = ImVec2((first.at.x + second.at.x) * 0.5F, (first.at.y + second.at.y) * 0.5F),
      .spread = std::max(std::hypot(first.at.x - second.at.x, first.at.y - second.at.y), 1.0F)};
  const std::optional<PinchPair> before = std::exchange(pinch_, now);
  if (!before) {
    pinch_start_ = now.centre;
    return std::nullopt;
  }
  if (before->first != now.first || before->second != now.second) {
    return std::nullopt;  // another pair: it starts from where it is, without a jump
  }
  if (before->centre.x == now.centre.x && before->centre.y == now.centre.y
      && before->spread == now.spread) {
    return std::nullopt;
  }
  return PinchStep{.start = pinch_start_,
                   .from = before->centre,
                   .to = now.centre,
                   .scale = now.spread / before->spread};
}

bool TouchTranslator::Busy() const {
  const ImGuiContext* context = ImGui::GetCurrentContext();
  return !queue_.empty() || gesture_ != Gesture::kNone || scroll_.Flinging()
         || (context != nullptr && !context->InputEventsQueue.empty());
}

void TouchTranslator::Down(const TouchPoint& point, ImGuiIO& io) {
  fingers_.push_back({.id = point.finger, .at = ImVec2(point.x, point.y)});
  if (gesture_ == Gesture::kNone) {
    gesture_ = Gesture::kPress;
    primary_ = point.finger;
    origin_ = last_ = ImVec2(point.x, point.y);
    origin_time_ = last_time_ = point.time;
    past_slop_ = false;
    caught_ = scroll_.Catches();
    scroll_.Stop();
    MouseAt(io, origin_);
    // A touch that catches a fling only stops it: it presses nothing, which an item that acts
    // on the press (a tab, a slider) would take as a choice.
    if (!caught_) {
      Button(io, true);
    }
    return;
  }
  // Another finger: a pinch, and whatever the first one pressed must not click.
  if (gesture_ == Gesture::kPress || gesture_ == Gesture::kDrag) {
    CancelPress(io);
  } else if (gesture_ == Gesture::kScroll) {
    Leave(io);
  }
  scroll_.Stop();
  gesture_ = Gesture::kPinch;
}

void TouchTranslator::Move(const TouchPoint& point, ImGuiIO& io) {
  for (Finger& finger : fingers_) {
    if (finger.id == point.finger) {
      finger.at = ImVec2(point.x, point.y);
    }
  }
  if (point.finger != primary_ || gesture_ == Gesture::kPinch || gesture_ == Gesture::kNone) {
    return;
  }
  last_ = ImVec2(point.x, point.y);
  last_time_ = point.time;
  if (gesture_ == Gesture::kPress && !past_slop_) {
    past_slop_ = std::hypot(last_.x - origin_.x, last_.y - origin_.y) > config_.slop;
    if (!past_slop_) {
      MouseAt(io, last_);  // a finger is never quite still
    }
  } else if (gesture_ == Gesture::kDrag) {
    MouseAt(io, last_);
  } else if (gesture_ == Gesture::kScroll) {
    scroll_.Follow(last_, last_time_);
  }
}

void TouchTranslator::Lift(const TouchPoint& point, ImGuiIO& io) {
  std::erase_if(fingers_, [&point](const Finger& finger) { return finger.id == point.finger; });
  if (gesture_ == Gesture::kPinch) {
    if (fingers_.empty()) {
      gesture_ = Gesture::kNone;
    }
    return;
  }
  if (point.finger != primary_ || gesture_ == Gesture::kNone) {
    return;
  }
  const bool up = point.phase == Phase::kUp;
  const bool taps = gesture_ == Gesture::kPress && !past_slop_ && !caught_;
  // Past the slop and up before Dear ImGui saw the press: a flick, which scrolls.
  const bool flicks = gesture_ == Gesture::kPress && past_slop_ && up;
  if (up && (taps || gesture_ == Gesture::kDrag)) {
    MouseAt(io, ImVec2(point.x, point.y));
    Button(io, false);
    Leave(io);
  } else if (gesture_ == Gesture::kScroll || flicks) {
    if (flicks) {
      CancelPress(io);
      StartScroll();
    } else {
      Leave(io);  // the press ended when the scroll began
    }
    if (up) {
      scroll_.Follow(ImVec2(point.x, point.y), point.time);
      scroll_.Release(point.time);
    } else {
      scroll_.Stop();
    }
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
  if (gesture_ != Gesture::kPress || !past_slop_ || (!seen && !caught_)) {
    return;
  }
  if (caught_) {  // nothing was pressed: the finger scrolls on what it stopped
    MouseAt(io, last_);
    StartScroll();
    return;
  }
  if (ActiveItemKeepsTheDrag()) {
    gesture_ = Gesture::kDrag;
    MouseAt(io, last_);
    return;
  }
  CancelPress(io);
  MouseAt(io, last_);  // over the content that scrolls
  StartScroll();
}

void TouchTranslator::StartScroll() {
  gesture_ = Gesture::kScroll;
  // From where the finger went down: the content moves as if it had been held from the start.
  scroll_.Begin(WindowAt(origin_), origin_, origin_time_);
  scroll_.Follow(last_, last_time_);
}

}  // namespace dsb::app_ui
