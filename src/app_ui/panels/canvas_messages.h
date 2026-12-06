#pragma once

#include "app_context.h"
#include "canvas_layout.h"

namespace dsb::app_ui {

/// The canvas without a story: points at the sidebar and the palette.
void DrawNoStory(const AppContext& app);

/// A card over the story's last good picture saying why it failed, or why it did not open, with
/// "Copy error" and, if it opened, "Restart story".
void DrawFailure(const AppContext& app, const CanvasArea& area);

}  // namespace dsb::app_ui
