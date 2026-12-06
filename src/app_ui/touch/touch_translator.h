#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include <imgui.h>

#include "dsb/app_ui/touch_point.h"

#include "touch/pinch.h"
#include "touch/touch_scroll.h"

namespace dsb::app_ui {

struct TouchConfig {
  /// How far a finger may move, in window coordinates, and still tap.
  float slop = 10.0F;
};

/// Turns the fingers on the workbench into the mouse input Dear ImGui understands:
/// - a finger that lifts within the slop taps: it clicks where it went down;
/// - a finger that moves past the slop drags the item under it when that item keeps drags
///   (ActiveItemKeepsTheDrag: sliders, splitters, handles, the story), and otherwise scrolls
///   (TouchScroll): its press is released where nothing can be clicked, and the content follows
///   the finger, and after a quick release flings on;
/// - a finger that goes down on a fling stops it, and does not tap;
/// - a second finger ends the press without a click, and the fingers pinch: Pinch() says what
///   the first two did each frame, for whatever is under them to zoom and pan.
/// After every lift the mouse leaves the window, so nothing stays hovered under a finger that
/// is gone.
class TouchTranslator {
 public:
  explicit TouchTranslator(TouchConfig config = {}, FlingConfig fling = {})
      : config_(config), scroll_(fling) {}

  /// Keeps a finger event that arrived between frames, for the next Update.
  void OnTouch(const TouchPoint& point) { queue_.push_back(point); }

  /// Works through the kept events, queueing the mouse input they mean on `io` for the next
  /// frame. At the start of each frame, after NewFrame, while the active item is known.
  void Update(ImGuiIO& io);

  /// A finger moves the content under it instead of the mouse.
  [[nodiscard]] bool Scrolling() const noexcept { return gesture_ == Gesture::kScroll; }
  /// The content goes on moving after the finger let go.
  [[nodiscard]] bool Flinging() const noexcept { return scroll_.Flinging(); }
  /// The window a finger last scrolled along `axis`, while it exists; null otherwise.
  [[nodiscard]] ImGuiWindow* Scrolled(ImGuiAxis axis) const { return scroll_.Target(axis); }
  /// Two or more fingers are down: a pinch.
  [[nodiscard]] bool TwoFingers() const noexcept { return gesture_ == Gesture::kPinch; }
  /// What the pinching fingers did since the last Update; none when they did not move, or no
  /// pinch goes on.
  [[nodiscard]] const std::optional<PinchStep>& Pinch() const noexcept { return pinch_step_; }
  /// Whether frames are still needed to finish what the fingers started.
  [[nodiscard]] bool Busy() const;

 private:
  enum class Gesture : std::uint8_t { kNone, kPress, kDrag, kScroll, kPinch };

  struct Finger {
    std::int64_t id = 0;
    ImVec2 at;
  };

  // The two pinching fingers as the last Update left them.
  struct PinchPair {
    std::int64_t first = 0;
    std::int64_t second = 0;
    ImVec2 centre;
    float spread = 0.0F;
  };

  void Down(const TouchPoint& point, ImGuiIO& io);
  void Move(const TouchPoint& point, ImGuiIO& io);
  void Lift(const TouchPoint& point, ImGuiIO& io);
  // A press that moved past the slop becomes a drag or a scroll, once Dear ImGui has seen it.
  void Decide(ImGuiIO& io);
  // The content under where the finger went down follows it from there.
  void StartScroll();
  // What the first two fingers did since the last call.
  [[nodiscard]] std::optional<PinchStep> StepPinch();

  TouchConfig config_;
  std::vector<TouchPoint> queue_;
  std::vector<Finger> fingers_;  ///< Those down, in the order they went down.
  Gesture gesture_ = Gesture::kNone;
  std::int64_t primary_ = 0;  ///< The finger of the press, drag or scroll.
  ImVec2 origin_;             ///< Where it went down.
  double origin_time_ = 0.0;  ///< When.
  ImVec2 last_;               ///< Where it is.
  double last_time_ = 0.0;    ///< When it got there.
  bool past_slop_ = false;    ///< It moved past the slop: it no longer taps.
  bool caught_ = false;       ///< It went down on a fling, to stop it: it does not tap.
  TouchScroll scroll_;
  std::optional<PinchPair> pinch_;
  ImVec2 pinch_start_;  ///< The centre of the first pair, when the pinch began.
  std::optional<PinchStep> pinch_step_;
};

}  // namespace dsb::app_ui
