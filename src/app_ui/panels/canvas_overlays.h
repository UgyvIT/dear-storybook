#pragma once

#include <imgui.h>

#include "canvas_layout.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// The rulers' thickness, in unscaled pixels.
inline constexpr float kRulerSize = 20.0F;

/// The canvas area left for the story once the rulers, along the top and the left of `area`,
/// have taken their strips.
[[nodiscard]] CanvasArea InsideRulers(const CanvasArea& area, const Tokens& tokens);

/// Rulers along the top and left of `area` in story pixels, 0 at the image's corner, with the
/// image's extent shaded on them.
void PaintRulers(ImDrawList& list, const Tokens& tokens, const CanvasArea& area,
                 const CanvasLayout& layout);

/// A faint 8-story-pixel grid over the image, for checking alignment; nothing when the lines
/// would be too close to tell apart.
void PaintGrid(ImDrawList& list, const Tokens& tokens, const CanvasLayout& layout);

}  // namespace dsb::app_ui
