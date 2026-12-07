#pragma once

#include "dsb/image/image.h"

#include "canvas_layout.h"

namespace dsb::harness {

/// The part of the canvas a capture covers, read from the current context after a frame. With
/// an auto layout: every active, visible window (the story's, and any popup or tooltip it
/// opened) as far as it shows (a child window cut off by its parent ends where the parent
/// does), plus the padding, in whole pixels, clamped to the canvas; empty when nothing is
/// visible yet (a new window stays hidden in its first frame while it measures itself). With
/// a fixed layout: the whole canvas.
[[nodiscard]] Rect CaptureRegion(const CanvasLayout& layout);

}  // namespace dsb::harness
