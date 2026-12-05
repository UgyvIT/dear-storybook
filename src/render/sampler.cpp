#include "sampler.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "fixed_point.h"

namespace dsb::render {
namespace {

constexpr std::int64_t kWeightOne = 256;  // 8 fractional bits
constexpr double kMaxTexelCoordinate = 1.0e12;

struct Tap {
  int first = 0;             ///< Left (or top) texel, clamped.
  int second = 0;            ///< Right (or bottom) texel, clamped.
  std::uint32_t weight = 0;  ///< Weight of `second`, 0..255.
};

Tap MakeTap(std::int64_t coordinate, int size) {
  const std::int64_t index = FloorDiv(coordinate, kWeightOne);
  const auto clamp = [size](std::int64_t i) {
    return static_cast<int>(std::clamp<std::int64_t>(i, 0, size - 1));
  };
  return {clamp(index), clamp(index + 1),
          static_cast<std::uint32_t>(coordinate - (index * kWeightOne))};
}

std::uint8_t Mix(std::uint32_t c00, std::uint32_t c10, std::uint32_t c01, std::uint32_t c11,
                 std::uint32_t wx, std::uint32_t wy) {
  const std::uint32_t ix = 256U - wx;
  const std::uint32_t iy = 256U - wy;
  const std::uint32_t sum =
      (c00 * ix * iy) + (c10 * wx * iy) + (c01 * ix * wy) + (c11 * wx * wy) + 32768U;
  return static_cast<std::uint8_t>(sum >> 16U);
}

}  // namespace

Rgba8 TextureView::Texel(int x, int y) const noexcept {
  const auto cx = static_cast<std::size_t>(std::clamp(x, 0, width - 1));
  const auto cy = static_cast<std::size_t>(std::clamp(y, 0, height - 1));
  const std::size_t index = (cy * static_cast<std::size_t>(width)) + cx;
  if (format == TexelFormat::kAlpha8) {
    return {255, 255, 255, pixels[index]};
  }
  const std::uint8_t* texel = pixels + (index * 4);
  return {texel[0], texel[1], texel[2], texel[3]};
}

std::int64_t ToTexelCoordinate(double uv, int size) noexcept {
  if (std::isnan(uv)) {
    return 0;
  }
  const double scaled =
      std::clamp(uv * size * kWeightOne, -kMaxTexelCoordinate, kMaxTexelCoordinate);
  return static_cast<std::int64_t>(std::floor(scaled + 0.5)) - (kWeightOne / 2);
}

Rgba8 SampleBilinear(const TextureView& texture, double u, double v) noexcept {
  const Tap x = MakeTap(ToTexelCoordinate(u, texture.width), texture.width);
  const Tap y = MakeTap(ToTexelCoordinate(v, texture.height), texture.height);
  if (x.weight == 0 && y.weight == 0) {
    return texture.Texel(x.first, y.first);
  }
  const Rgba8 c00 = texture.Texel(x.first, y.first);
  const Rgba8 c10 = texture.Texel(x.second, y.first);
  const Rgba8 c01 = texture.Texel(x.first, y.second);
  const Rgba8 c11 = texture.Texel(x.second, y.second);
  return {Mix(c00.r, c10.r, c01.r, c11.r, x.weight, y.weight),
          Mix(c00.g, c10.g, c01.g, c11.g, x.weight, y.weight),
          Mix(c00.b, c10.b, c01.b, c11.b, x.weight, y.weight),
          Mix(c00.a, c10.a, c01.a, c11.a, x.weight, y.weight)};
}

}  // namespace dsb::render
