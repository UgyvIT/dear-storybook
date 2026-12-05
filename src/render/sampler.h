#pragma once

// Bilinear texture sampling in integers: clamp to edge, texel centres at (i + 0.5) / size, and
// 8-bit fractional weights, like GL_LINEAR with GL_CLAMP_TO_EDGE but bit-exact everywhere.

#include <cstdint>

#include "dsb/image/image.h"

namespace dsb::render {

enum class TexelFormat {
  kRgba32,  ///< R, G, B, A bytes.
  kAlpha8,  ///< One coverage byte, read as white with that alpha.
};

/// Pixels a renderer may sample; does not own them.
struct TextureView {
  const std::uint8_t* pixels = nullptr;
  int width = 0;
  int height = 0;
  TexelFormat format = TexelFormat::kRgba32;

  [[nodiscard]] bool Valid() const noexcept { return pixels != nullptr && width > 0 && height > 0; }
  /// The texel at (x, y), clamped to the texture.
  [[nodiscard]] Rgba8 Texel(int x, int y) const noexcept;
};

/// A texture coordinate in texels with 8 fractional bits: texel = coordinate / 256, measured
/// so that 0 is the centre of texel 0.
[[nodiscard]] std::int64_t ToTexelCoordinate(double uv, int size) noexcept;

/// The bilinear sample at (u, v) in [0, 1] texture space; requires texture.Valid().
[[nodiscard]] Rgba8 SampleBilinear(const TextureView& texture, double u, double v) noexcept;

}  // namespace dsb::render
