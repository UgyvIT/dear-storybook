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

/// The story image at its layout, with a soft shadow and an outline. The texture is drawn at
/// the density the zoom asks for, so it maps 1:1 to the screen; zoomed in past the densest
/// rendering it is sampled nearest-neighbour, every texel a crisp square.
void PaintStory(ImDrawList& list, const Tokens& tokens, const CanvasTexture& texture,
                const CanvasLayout& layout, const FrameLook& look);

/// The caption chip above the frame ("390 x 844 · Phone") and, while the canvas has input,
/// the "Esc to release" hint at its right.
void PaintCaption(ImDrawList& list, const Tokens& tokens, const CanvasLayout& layout,
                  std::string_view caption, bool focused);

}  // namespace dsb::app_ui
