#pragma once

#include "theme/tokens.h"

namespace dsb::app_ui {

/// Which way a splitter divides: kVertical draws a vertical bar between regions side by side.
enum class SplitAxis { kVertical, kHorizontal };

struct SplitRange {
  float min = 0.0F;  ///< In scaled pixels, like the size.
  float max = 0.0F;
};

/// A bar between two regions that the mouse drags to resize the first one: 1 px of border
/// colour inside a 6 px grip, accent while hovered or dragged. `size` is the first region's
/// width (or height), kept within `range`; the bar spans `length` pixels (0 = the rest of the
/// window). Returns whether `size` changed.
bool Splitter(const Tokens& tokens, const char* id, SplitAxis axis, float& size,
              const SplitRange& range, float length = 0.0F);

}  // namespace dsb::app_ui
