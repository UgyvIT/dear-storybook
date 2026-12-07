#include "dsb/describe/detail/float_format.h"

#include <array>
#include <charconv>
#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <system_error>

namespace dsb::describe::detail {
namespace {

template <class T>
std::string Shortest(T value) {
  std::array<char, 64> buffer{};
  const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
  if (error != std::errc{}) {
    return "0";
  }
  return {buffer.data(), end};
}

}  // namespace

double ShortestFloat(float value) noexcept {
  std::array<char, 64> buffer{};
  const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
  auto result = static_cast<double>(value);
  if (error == std::errc{}) {
    std::from_chars(buffer.data(), end, result);
  }
  return result;
}

std::optional<float> NarrowToFloat(double value) noexcept {
  constexpr float kMax = std::numeric_limits<float>::max();  // 0x1.fffffep127
  // Halfway from FLT_MAX to the next power of two, where rounding turns to infinity.
  constexpr double kRoundsToInfinity = 0x1.ffffffp127;
  const double magnitude = std::abs(value);
  if (std::isfinite(value) && magnitude >= kRoundsToInfinity) {
    return std::nullopt;
  }
  if (std::isfinite(value) && magnitude > static_cast<double>(kMax)) {
    return std::copysign(kMax, static_cast<float>(value));  // what rounding to nearest gives
  }
  return static_cast<float>(value);
}

std::string FormatFloat(float value) {
  return Shortest(value);
}

std::string FormatDouble(double value) {
  return Shortest(value);
}

}  // namespace dsb::describe::detail
