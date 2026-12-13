#pragma once

#include <chrono>

namespace dsb::app_platform {

/// Decides when the main loop renders, so that an idle workbench costs next to nothing:
/// - continuously while the client asks for it (animation, input focus) or a smoke test counts
///   frames; vsync then sets the pace;
/// - otherwise only after input, for a few frames so that ImGui settles (hover states, layouts
///   that take two frames), plus a slow heartbeat so that time-based UI such as tooltip delays
///   still progresses without input.
/// Without vsync it also caps the frame rate, so that continuous rendering cannot spin a core.
/// Pure logic, no SDL: the loop feeds it what happened and asks it what to do.
class FramePacer {
 public:
  /// Frames rendered after the last event before the loop waits again.
  static constexpr int kFramesAfterActivity = 3;
  /// Longest wait for input while idle.
  static constexpr std::chrono::milliseconds kIdleHeartbeat{250};
  /// Without vsync, keep the normal 60 Hz budget except during scroll input.
  static constexpr std::chrono::nanoseconds kMinFrameTime{16'666'667};

  // Leave scheduling headroom above 144 Hz on systems without swap pacing.
  static constexpr auto kScrollFrameTime = std::chrono::nanoseconds{1'000'000'000 / 165};

  explicit FramePacer(bool vsync) noexcept : vsync_(vsync) {}

  /// How long the loop may block waiting for an event before it renders the next frame; zero
  /// means render now. `continuous` is true while the client wants continuous frames.
  [[nodiscard]] std::chrono::milliseconds EventWait(bool continuous) const noexcept;

  /// For a loop that the display calls once per refresh instead of one that waits for events
  /// (the web): whether to render now, `since_last_frame` after the previous frame started.
  /// The same frames are due as EventWait lets through: at once while continuous or after
  /// input, otherwise once per idle heartbeat.
  [[nodiscard]] bool FrameDue(bool continuous,
                              std::chrono::nanoseconds since_last_frame) const noexcept {
    return since_last_frame >= EventWait(continuous);
  }

  /// An event arrived: render the next kFramesAfterActivity frames.
  void OnActivity() noexcept { frames_after_activity_ = kFramesAfterActivity; }

  /// Wheel ticks and scrollbar drags use the short budget through the settling frames.
  void OnScroll() noexcept {
    OnActivity();
    scroll_frames_ = kFramesAfterActivity;
  }

  /// A frame was rendered in `frame_time`; returns how long to sleep before the next one.
  [[nodiscard]] std::chrono::nanoseconds OnFrameRendered(
      std::chrono::nanoseconds frame_time) noexcept;

 private:
  bool vsync_;
  int scroll_frames_ = 0;
  int frames_after_activity_ = kFramesAfterActivity;  // the first frames settle the layout too
};

}  // namespace dsb::app_platform
