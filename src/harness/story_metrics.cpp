#include "story_metrics.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace dsb::harness {

std::int64_t MedianRenderTime(std::span<const FrameMetrics> frames) {
  if (frames.empty()) {
    return 0;
  }
  std::vector<std::int64_t> times;
  times.reserve(frames.size());
  for (const FrameMetrics& frame : frames) {
    times.push_back(frame.render_time_us);
  }
  std::ranges::sort(times);
  const std::size_t middle = times.size() / 2;
  if (times.size() % 2 == 1) {
    return times[middle];
  }
  return (times[middle - 1] + times[middle]) / 2;
}

}  // namespace dsb::harness
