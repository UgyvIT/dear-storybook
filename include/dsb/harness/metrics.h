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

  bool operator==(const FrameMetrics&) const = default;
};

/// What rendering a story once produced (RenderStory): the captured frame's draw data, the
/// image, and what went wrong on the way. Budgets and reports are checked against these.
struct StoryMetrics {
  int vertices = 0;  ///< Of the captured frame, like the three counts after it.
  int indices = 0;
  int draw_commands = 0;
  int draw_lists = 0;
  /// The median over the frames of the story's render function; wall-clock time.
  std::int64_t render_time_us = 0;
  int image_width = 0;
  int image_height = 0;
  int warning_count = 0;  ///< Log entries at warning level or above, over all frames.
  /// Custom draw callbacks the software renderer cannot run.
  std::int64_t skipped_callbacks = 0;

  bool operator==(const StoryMetrics&) const = default;
};

}  // namespace dsb::harness
