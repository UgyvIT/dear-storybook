#pragma once

#include <cstdint>

namespace dsb::harness {

/// What one story frame produced: the size of its draw data, how long the story's render
/// function took, and how many warnings it caused.
struct FrameMetrics {
  int frame = 0;  ///< The session frame, counted from 0 at every (re)start.
  int vertices = 0;
  int indices = 0;
  int draw_commands = 0;
  int draw_lists = 0;
  /// Wall-clock time of the story's render function. The only measurement that is not
  /// reproducible.
  std::int64_t render_time_us = 0;
  int warnings = 0;  ///< Log entries at warning level or above logged during the frame.
};

}  // namespace dsb::harness
