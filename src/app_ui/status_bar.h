#pragma once

#include "app_context.h"

namespace dsb::app_ui {

/// The bottom bar's content: the story's path on the left; its last frame's cost (render time,
/// vertices, warnings) and the workbench's frame rate on the right. `timings` false leaves out
/// the wall-clock parts, render time and frame rate.
void DrawStatusBar(const AppContext& app, bool timings);

}  // namespace dsb::app_ui
