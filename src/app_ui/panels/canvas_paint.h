#pragma once

#include <string_view>

#include "canvas_layout.h"
#include "canvas_texture.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// How the story's frame is drawn this frame.
struct FrameLook {
  bool focused = false;       ///< The canvas has input: accent outline and the release hint.
  bool frame = true;          ///< Outline and shadow (CanvasOptions::frame).
  bool checkerboard = false;  ///< A transparent background shows the checkerboard through.
};

/// The surround the story floats on.
void PaintSurround(ImDrawList& list, const Tokens& tokens, const CanvasArea& area);

/// The story image at its layout, with a soft shadow, an outline and, when zoomed in,
/// nearest-neighbour sampling so every story pixel stays a crisp square.
void PaintStory(ImDrawList& list, const Tokens& tokens, const CanvasTexture& texture,
                const CanvasLayout& layout, const FrameLook& look);

/// The caption chip above the frame ("390 x 844 · Phone") and, while the canvas has input,
/// the "Esc to release" hint at its right.
void PaintCaption(ImDrawList& list, const Tokens& tokens, const CanvasLayout& layout,
                  std::string_view caption, bool focused);

}  // namespace dsb::app_ui
