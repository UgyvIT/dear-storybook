#pragma once

#include "canvas_layout.h"

namespace dsb::harness {

/// The name of the window that hosts the story.
inline constexpr const char* kStoryWindowName = "##dsb_story";

/// Begins the borderless, backgroundless window the story draws into; the canvas behind it
/// shows the background zone. With an auto layout the window sits at the padding and fits its
/// content, so it has no padding of its own; with a fixed layout it fills the canvas (or the
/// container width) and the padding is its window padding. Popups the story opens keep the
/// style's padding. Always pair with EndStoryWindow().
void BeginStoryWindow(const CanvasLayout& layout);
void EndStoryWindow();

}  // namespace dsb::harness
