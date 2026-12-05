#pragma once

// Shared pieces of the dsb::det implementation. Private to dsb_imgui_config: only translation
// units compiled with strict floating point may include it.

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>

namespace dsb::det::detail {

inline constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
inline constexpr double kInfinity = std::numeric_limits<double>::infinity();

/// c[0] + x * (c[1] + x * (c[2] + ...)), evaluated innermost first.
template <std::size_t N>
[[nodiscard]] double Horner(double x, const std::array<double, N>& c) noexcept {
  double result = c[N - 1];
  for (std::size_t i = N - 1; i-- > 0;) {
    result = (result * x) + c[i];
  }
  return result;
}

/// The integer nearest to x (halves round up), as a double.
[[nodiscard]] inline double NearestInteger(double x) noexcept {
  return std::floor(x + 0.5);
}

}  // namespace dsb::det::detail
