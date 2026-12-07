#pragma once

#include <array>
#include <deque>

#include <imgui.h>
#include <imgui_internal.h>

namespace dsb::app_ui {

/// How content moves under a dragging finger and after it lets go.
struct FlingConfig {
  double sample_window = 0.08;   ///< Seconds of movement before the release that give its speed.
  float min_speed = 50.0F;       ///< Slower releases (px/s) just stop.
  float stop_speed = 4.0F;       ///< A fling ends below this speed (px/s).
  float catch_speed = 60.0F;     ///< A touch stops a faster fling instead of tapping (px/s).
  float time_constant = 0.325F;  ///< Seconds in which a fling's speed falls to 1/e.
};

/// The content a finger scrolls. It follows the finger one to one, along each axis in the window
/// that scrolls that way (the mouse wheel's choice), and after a quick release goes on at the
/// finger's speed, slowing down exponentially, until it is slow, reaches an end, or a new touch
/// stops it. The windows are scrolled directly: the wheel's step depends on the window's font
/// and size and it moves one axis at a time, so it cannot follow a finger exactly.
class TouchScroll {
 public:
  explicit TouchScroll(FlingConfig config = {}) : config_(config) {}

  /// Starts scrolling what `window` (the pressed one) scrolls with, from where the finger is.
  void Begin(ImGuiWindow* window, ImVec2 finger, double time);
  /// The finger moved to `finger`: the content moves by as much.
  void Follow(ImVec2 finger, double time);
  /// The finger lifted at `time`: a fling at its last speed, or a stop when it was slow.
  void Release(double time);
  /// Ends the scroll and any fling.
  void Stop();
  /// Once per frame: moves a fling on by `dt` seconds and scrolls the windows by what moved
  /// since the last call.
  void Update(float dt);

  [[nodiscard]] bool Flinging() const noexcept { return flinging_; }
  /// A fling fast enough that a touch only stops it: one about to stop lets a tap through.
  [[nodiscard]] bool Catches() const noexcept;
  /// The window the last scroll moved along `axis`, while it exists; null otherwise.
  [[nodiscard]] ImGuiWindow* Target(ImGuiAxis axis) const;

 private:
  struct Sample {
    double time = 0.0;
    ImVec2 finger;
  };

  /// Scrolls the windows by what moved since the last call.
  void Apply();
  [[nodiscard]] ImVec2 SpeedAt(double time);
  [[nodiscard]] bool Moves(ImGuiAxis axis) const;

  FlingConfig config_;
  std::array<ImGuiID, 2> targets_{};  ///< Per axis, the id of the window it scrolls; 0: none.
  /// Per axis, where the content should be, to the fraction of a pixel: the window keeps its
  /// scroll rounded, which would swallow the slow end of a fling and stop it short of an end.
  std::array<float, 2> positions_{};
  std::array<int, 2> set_in_frame_{-1, -1};  ///< Per axis, the frame that last set its scroll.
  ImVec2 finger_;                            ///< Where the content was last moved to follow.
  ImVec2 pending_;                           ///< Moved since the last Update.
  std::deque<Sample> samples_;               ///< The finger's recent positions.
  ImVec2 velocity_;                          ///< Of a fling, px/s.
  bool flinging_ = false;
};

}  // namespace dsb::app_ui
