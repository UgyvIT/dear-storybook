#include "dsb/describe/detail/float_format.h"

#include <array>
#include <charconv>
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

std::string FormatFloat(float value) {
  return Shortest(value);
}

std::string FormatDouble(double value) {
  return Shortest(value);
}

}  // namespace dsb::describe::detail
