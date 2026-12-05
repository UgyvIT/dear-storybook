#pragma once

// Vertex positions in 24.8 fixed point. Rasterizing in integers makes coverage independent of
// the compiler's floating-point code: two machines that agree on the float positions ImGui
// emits agree on every covered pixel.

#include <cmath>
#include <cstdint>

namespace dsb::render {

inline constexpr std::int32_t kSubpixelScale = 256;             // 8 fractional bits
inline constexpr std::int32_t kHalfPixel = kSubpixelScale / 2;  // offset of a pixel centre

/// Positions are clamped to +-2^20 pixels so that edge-function products stay below 2^59.
/// ImGui stays far inside that; only pathological geometry is distorted.
inline constexpr double kMaxCoordinate = 1048576.0;

struct FixedPoint {
  std::int32_t x = 0;
  std::int32_t y = 0;
  bool operator==(const FixedPoint&) const = default;
};

/// round(value * 256) with halves rounded up, after clamping; NaN becomes 0. Exact: the scaling
/// and the rounding offset are representable, so no platform rounds differently.
[[nodiscard]] inline std::int32_t ToFixed(float value) noexcept {
  if (std::isnan(value)) {
    return 0;
  }
  auto clamped = static_cast<double>(value);
  clamped = clamped < -kMaxCoordinate ? -kMaxCoordinate : clamped;
  clamped = clamped > kMaxCoordinate ? kMaxCoordinate : clamped;
  return static_cast<std::int32_t>(std::floor((clamped * kSubpixelScale) + 0.5));
}

[[nodiscard]] inline FixedPoint ToFixed(float x, float y) noexcept {
  return {ToFixed(x), ToFixed(y)};
}

/// The subpixel coordinate of the centre of pixel row or column `pixel`.
[[nodiscard]] constexpr std::int64_t PixelCentre(int pixel) noexcept {
  return (std::int64_t{pixel} * kSubpixelScale) + kHalfPixel;
}

/// Integer division rounding towards negative infinity (b > 0).
[[nodiscard]] constexpr std::int64_t FloorDiv(std::int64_t a, std::int64_t b) noexcept {
  const std::int64_t quotient = a / b;
  return (a % b != 0 && a < 0) ? quotient - 1 : quotient;
}

/// Integer division rounding towards positive infinity (b > 0).
[[nodiscard]] constexpr std::int64_t CeilDiv(std::int64_t a, std::int64_t b) noexcept {
  const std::int64_t quotient = a / b;
  return (a % b != 0 && a > 0) ? quotient + 1 : quotient;
}

}  // namespace dsb::render
