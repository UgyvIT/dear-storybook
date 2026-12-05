#pragma once

// The fast path for axis-aligned rectangles, which make up most of an ImGui frame's pixels:
// glyphs, filled frames and images. ImGui emits each as triangles (a, b, c) and (a, c, d).
//
// The fast path is bit-identical to drawing both triangles:
// - Coverage: the two triangles share the diagonal a-c, so with the top-left rule their union
//   covers exactly the pixel centres in [left, right) x [top, bottom).
// - Colour: the four vertices share one colour, as the triangle path's flat colour.
// - Texture: SetupQuad accepts a rectangle only if both triangles produce bit-identical
//   AttributePlanes for u and v, with u constant along y and v constant along x. Every pixel
//   then gets the same coordinates as on the triangle path, and they can be computed once per
//   column and once per row.

#include <array>
#include <optional>

#include "dsb/image/image.h"

#include "attribute_plane.h"
#include "sampler.h"
#include "triangle_raster.h"

namespace dsb::render {

struct QuadSetup {
  Rect bounds{};  ///< Pixels whose centres lie inside the rectangle (not clipped).
  AttributePlane u;
  AttributePlane v;
  Rgba8 colour{};
};

/// Recognises the rectangle that triangles (a, b, c) and (a, c, d) form; `vertices` is
/// {a, b, c, d}. std::nullopt when the fast path would not be exact: the shape is not an
/// axis-aligned rectangle with a and c opposite, the colours differ, or the UVs do not follow
/// the axes.
[[nodiscard]] std::optional<QuadSetup> SetupQuad(const std::array<RasterVertex, 4>& vertices);

/// Draws a recognised rectangle into `target`, touching only pixels inside `clip`, which must
/// lie inside the target. `texture` must be valid.
void RasterizeQuad(const QuadSetup& quad, const TextureView& texture, const Rect& clip,
                   Image& target, RasterStats& stats);

}  // namespace dsb::render
