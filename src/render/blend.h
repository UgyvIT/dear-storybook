#pragma once

// Integer colour arithmetic of the rasterizer, matching the OpenGL backend's pipeline:
// texel * vertex colour, then glBlendFuncSeparate(SRC_ALPHA, ONE_MINUS_SRC_ALPHA,
// ONE, ONE_MINUS_SRC_ALPHA). Rounded divisions by 255 keep white * white == white and opaque
// over anything == opaque.

#include <cstdint>

#include "dsb/image/image.h"

namespace dsb::render {

/// a * b / 255, rounded.
[[nodiscard]] constexpr std::uint8_t MultiplyChannels(std::uint32_t a, std::uint32_t b) noexcept {
  return static_cast<std::uint8_t>(((a * b) + 127U) / 255U);
}

/// The fragment colour: texel modulated by the interpolated vertex colour.
[[nodiscard]] constexpr Rgba8 Modulate(Rgba8 texel, Rgba8 colour) noexcept {
  return {MultiplyChannels(texel.r, colour.r), MultiplyChannels(texel.g, colour.g),
          MultiplyChannels(texel.b, colour.b), MultiplyChannels(texel.a, colour.a)};
}

/// `source` over `target`: colour weighted by source alpha, alpha accumulated. Starting from
/// transparent black, the target therefore holds premultiplied colour.
[[nodiscard]] constexpr Rgba8 BlendOver(Rgba8 target, Rgba8 source) noexcept {
  const std::uint32_t alpha = source.a;
  const std::uint32_t keep = 255U - alpha;
  const auto mix = [&](std::uint32_t src, std::uint32_t dst) {
    return static_cast<std::uint8_t>(((src * alpha) + (dst * keep) + 127U) / 255U);
  };
  return {mix(source.r, target.r), mix(source.g, target.g), mix(source.b, target.b),
          static_cast<std::uint8_t>(((alpha * 255U) + (target.a * keep) + 127U) / 255U)};
}

}  // namespace dsb::render
