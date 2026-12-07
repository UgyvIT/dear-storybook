#pragma once

// The scissor rectangle of a draw command, computed like the OpenGL backend so that clipping
// matches what the workbench shows on screen.

#include "dsb/image/image.h"

namespace dsb::render {

/// A rectangle in ImGui coordinates: (x0, y0) top-left, (x1, y1) bottom-right.
struct ClipRect {
  float x0 = 0.0F;
  float y0 = 0.0F;
  float x1 = 0.0F;
  float y1 = 0.0F;
};

/// The pixels a draw command may touch: (clip - display_pos) * framebuffer_scale, truncated
/// towards zero like glScissor's integer arguments (the size is truncated after subtracting,
/// as the backend does, and the rows are counted from the bottom of `target`, the framebuffer, as
/// GL counts them), then intersected with `target`. Empty for inverted clip rectangles.
[[nodiscard]] Rect ScissorRect(const ClipRect& clip, float display_x, float display_y,
                               float scale_x, float scale_y, const Rect& target);

}  // namespace dsb::render
