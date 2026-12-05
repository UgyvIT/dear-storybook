#pragma once

// The general triangle path: coverage from integer edge functions, colour and texture
// coordinates interpolated with plane equations in a fixed order, then sampled, modulated and
// blended in integers.

#include <array>
#include <cstdint>

#include "dsb/image/image.h"

#include "fixed_point.h"
#include "sampler.h"

namespace dsb::render {

struct RasterVertex {
  FixedPoint position{};
  float u = 0.0F;
  float v = 0.0F;
  Rgba8 colour{};
};

struct RasterStats {
  std::int64_t triangles = 0;  ///< Triangles that reached at least the clip rectangle.
  std::int64_t quads = 0;      ///< Rectangles the quad fast path drew (see quad_raster.h).
  std::int64_t pixels = 0;     ///< Pixels shaded and blended.
};

/// Draws one triangle into `target`, touching only pixels inside `clip`, which must lie inside
/// the target. `texture` must be valid.
void RasterizeTriangle(const std::array<RasterVertex, 3>& vertices, const TextureView& texture,
                       const Rect& clip, Image& target, RasterStats& stats);

}  // namespace dsb::render
