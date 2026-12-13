#include "frame_pacer.h"

#include <chrono>

namespace dsb::app_platform {

std::chrono::milliseconds FramePacer::EventWait(bool continuous) const noexcept {
  if (continuous || frames_after_activity_ > 0) {
    return std::chrono::milliseconds::zero();
  }
  return kIdleHeartbeat;
}

std::chrono::nanoseconds FramePacer::OnFrameRendered(std::chrono::nanoseconds frame_time) noexcept {
  if (frames_after_activity_ > 0) {
    --frames_after_activity_;
  }
  const auto budget = scroll_frames_ > 0 ? kScrollFrameTime : kMinFrameTime;
  if (scroll_frames_ > 0) {
    --scroll_frames_;
  }
  if (vsync_ || frame_time >= budget) {
    return std::chrono::nanoseconds::zero();
  }
  return budget - frame_time;
}

}  // namespace dsb::app_platform
