#pragma once

// Portable transcendental functions for Dear ImGui and the software rasterizer.
//
// libm's sinf, atan2f, powf ... differ between glibc, MSVC and Apple in the last bits, and so
// would the geometry ImGui emits for arcs, circles, colour wheels and logarithmic sliders. These
// functions use only IEEE-754 double +, -, *, /, sqrt and exact operations (floor, fmod, frexp,
// ldexp, copysign), which every conforming platform evaluates identically, so the results are
// bit-identical everywhere. They are compiled out of line with strict floating point; keep them
// out of line, because a caller's translation unit may allow fused multiply-add.
//
// Accuracy against glibc: sin, cos, atan, atan2, acos, exp and log are within 3 units in the
// last place (sin and cos for |x| <= 1e6). Pow's double error grows with |y * log(x)|, to about
// 150 units at |y * log(x)| = 90. The float overloads round the double result and stay within
// one float unit of glibc's sinf, powf ...

namespace dsb::det {

[[nodiscard]] double Sin(double x) noexcept;
[[nodiscard]] double Cos(double x) noexcept;
[[nodiscard]] double Atan(double x) noexcept;
[[nodiscard]] double Atan2(double y, double x) noexcept;
[[nodiscard]] double Acos(double x) noexcept;
[[nodiscard]] double Exp(double x) noexcept;
[[nodiscard]] double Log(double x) noexcept;
[[nodiscard]] double Pow(double x, double y) noexcept;

// Conversions only, so these are safe to inline under any floating-point flags.
[[nodiscard]] inline float Sin(float x) noexcept {
  return static_cast<float>(Sin(static_cast<double>(x)));
}
[[nodiscard]] inline float Cos(float x) noexcept {
  return static_cast<float>(Cos(static_cast<double>(x)));
}
[[nodiscard]] inline float Atan2(float y, float x) noexcept {
  return static_cast<float>(Atan2(static_cast<double>(y), static_cast<double>(x)));
}
[[nodiscard]] inline float Acos(float x) noexcept {
  return static_cast<float>(Acos(static_cast<double>(x)));
}
[[nodiscard]] inline float Log(float x) noexcept {
  return static_cast<float>(Log(static_cast<double>(x)));
}
[[nodiscard]] inline float Pow(float x, float y) noexcept {
  return static_cast<float>(Pow(static_cast<double>(x), static_cast<double>(y)));
}

}  // namespace dsb::det
