#pragma once

// The perceptual colour metric of the diff, from "Measuring perceived color difference using YIQ
// NTSC transmission color space in mobile applications" (Kotsarenko, Ramos) as used by
// pixelmatch. Colours are blended over white first, so a transparent pixel equals white.

#include <cstdint>

#include "dsb/image/image.h"

namespace dsb::detail {

/// The largest ColorDistance between two colours (black against white is about 32857).
inline constexpr double kMaxColorDistance = 35215.0;

struct Yiq {
  double y = 0.0;  ///< Brightness.
  double i = 0.0;  ///< Orange-blue chrominance.
  double q = 0.0;  ///< Purple-green chrominance.
};

/// Channel value of `colour` composited over white with coverage `alpha` (0..1).
[[nodiscard]] constexpr double BlendWithWhite(double channel, double alpha) noexcept {
  return 255.0 + ((channel - 255.0) * alpha);
}

[[nodiscard]] constexpr double Brightness(double r, double g, double b) noexcept {
  return (r * 0.29889531) + (g * 0.58662247) + (b * 0.11448223);
}

[[nodiscard]] constexpr Yiq ToYiq(Rgba8 colour) noexcept {
  double r = colour.r;
  double g = colour.g;
  double b = colour.b;
  if (colour.a < 255) {
    const double alpha = colour.a / 255.0;
    r = BlendWithWhite(r, alpha);
    g = BlendWithWhite(g, alpha);
    b = BlendWithWhite(b, alpha);
  }
  return {.y = Brightness(r, g, b),
          .i = (r * 0.59597799) - (g * 0.27417610) - (b * 0.32180189),
          .q = (r * 0.21147017) - (g * 0.52261711) + (b * 0.31114694)};
}

/// The perceptual distance between two colours, 0 .. kMaxColorDistance.
[[nodiscard]] constexpr double ColorDistance(Rgba8 a, Rgba8 b) noexcept {
  if (a == b) {
    return 0.0;
  }
  const Yiq first = ToYiq(a);
  const Yiq second = ToYiq(b);
  const double y = first.y - second.y;
  const double i = first.i - second.i;
  const double q = first.q - second.q;
  return (0.5053 * y * y) + (0.299 * i * i) + (0.1957 * q * q);
}

/// How much brighter `a` is than `b` (negative when darker), both blended over white.
[[nodiscard]] constexpr double BrightnessDelta(Rgba8 a, Rgba8 b) noexcept {
  return a == b ? 0.0 : ToYiq(a).y - ToYiq(b).y;
}

/// The light grey a pixel becomes in the diff image: its brightness, faded towards white.
[[nodiscard]] constexpr std::uint8_t FadedGrey(Rgba8 colour, double fade) noexcept {
  const double brightness = Brightness(colour.r, colour.g, colour.b);
  const double value = BlendWithWhite(brightness, fade * colour.a / 255.0);
  // value is in [0, 255], where adding 0.5 and truncating rounds correctly; std::lround would
  // do the same but is not constexpr.
  return static_cast<std::uint8_t>(value + 0.5);  // NOLINT(bugprone-incorrect-roundings)
}

}  // namespace dsb::detail
