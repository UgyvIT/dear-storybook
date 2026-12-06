#pragma once

#include <cstdint>
#include <vector>

#include <imgui.h>

#include "dsb/app_ui/touch_point.h"

namespace dsb::app_ui {

struct TouchConfig {
  /// How far a finger may move, in window coordinates, and still tap.
  float slop = 10.0F;
};

/// Turns the fingers on the workbench into the mouse input Dear ImGui understands:
/// - a finger that lifts within the slop taps: it clicks where it went down;
/// - a finger that moves past the slop drags the item under it when that item keeps drags
///   (ActiveItemKeepsTheDrag: sliders, splitters, handles, the story), and otherwise scrolls:
///   its press is released where nothing can be clicked;
/// - a second finger ends the press without a click, and the fingers pinch.
/// After every lift the mouse leaves the window, so nothing stays hovered under a finger that
/// is gone.
class TouchTranslator {
 public:
  explicit TouchTranslator(TouchConfig config = {}) : config_(config) {}

  /// Keeps a finger event that arrived between frames, for the next Update.
  void OnTouch(const TouchPoint& point) { queue_.push_back(point); }

  /// Works through the kept events, queueing the mouse input they mean on `io` for the next
  /// frame. At the start of each frame, after NewFrame, while the active item is known.
  void Update(ImGuiIO& io);

  /// A finger moves the content under it instead of the mouse.
  [[nodiscard]] bool Scrolling() const noexcept { return gesture_ == Gesture::kScroll; }
  /// Two or more fingers are down: a pinch.
  [[nodiscard]] bool TwoFingers() const noexcept { return gesture_ == Gesture::kPinch; }
  /// Whether frames are still needed to finish what the fingers started.
  [[nodiscard]] bool Busy() const;

 private:
  enum class Gesture : std::uint8_t { kNone, kPress, kDrag, kScroll, kPinch };

  void Down(const TouchPoint& point, ImGuiIO& io);
  void Move(const TouchPoint& point, ImGuiIO& io);
  void Lift(const TouchPoint& point, ImGuiIO& io);
  // A press that moved past the slop becomes a drag or a scroll, once Dear ImGui has seen it.
  void Decide(ImGuiIO& io);

  TouchConfig config_;
  std::vector<TouchPoint> queue_;
  std::vector<std::int64_t> fingers_;  ///< Those down.
  Gesture gesture_ = Gesture::kNone;
  std::int64_t primary_ = 0;  ///< The finger of the press, drag or scroll.
  ImVec2 origin_;             ///< Where it went down.
  ImVec2 last_;               ///< Where it is.
  bool past_slop_ = false;    ///< It moved past the slop: it no longer taps.
};

}  // namespace dsb::app_ui
