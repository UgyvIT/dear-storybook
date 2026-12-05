#pragma once

#include "dsb/image/image.h"

namespace dsb {

/// The part of `image` inside `rect`, clipped to the image (empty if nothing remains).
[[nodiscard]] Image Crop(const Image& image, const Rect& rect);

/// Shrinks `image` by the smallest integer factor that makes both sides at most `max_side`,
/// averaging each factor x factor block (partial blocks at the edges average what they cover).
/// Colours are weighted by alpha, so transparent pixels do not darken edges. Images that fit
/// are returned unchanged.
[[nodiscard]] Image DownscaleToFit(const Image& image, int max_side);

/// Copies `source` into `target` with its top-left corner at (x, y), clipped to the target.
/// Pixels are replaced, not blended.
void Blit(Image& target, const Image& source, int x, int y);

/// Sets every pixel of `rect` (clipped to the image) to `colour`.
void Fill(Image& image, const Rect& rect, Rgba8 colour);

/// Converts premultiplied colour (as produced by blending onto a transparent canvas) to
/// straight alpha. Fully transparent pixels become transparent black.
void Unpremultiply(Image& image);

}  // namespace dsb
