#include "dsb/describe/color_text.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <optional>
#include <string>
#include <string_view>

#include "dsb/base/strings.h"

namespace dsb::describe {
namespace {

constexpr float kChannelMax = 255.0F;

// A NaN channel is none: std::clamp would pass it on, and std::lround's result for it is
// unspecified.
int ToByte(float channel) {
  if (std::isnan(channel)) {
    return 0;
  }
  return static_cast<int>(std::lround(std::clamp(channel, 0.0F, 1.0F) * kChannelMax));
}

std::optional<float> ParseChannel(std::string_view two_digits) {
  const std::optional<int> high = HexDigitValue(two_digits[0]);
  const std::optional<int> low = HexDigitValue(two_digits[1]);
  if (!high || !low) {
    return std::nullopt;
  }
  return static_cast<float>((*high * 16) + *low) / kChannelMax;
}

}  // namespace

std::string FormatHexColor(const Color4& color) {
  std::string text =
      std::format("#{:02X}{:02X}{:02X}", ToByte(color.r), ToByte(color.g), ToByte(color.b));
  if (ToByte(color.a) != static_cast<int>(kChannelMax)) {
    text += std::format("{:02X}", ToByte(color.a));
  }
  return text;
}

std::optional<Color4> ParseHexColor(std::string_view text) {
  if (!text.starts_with('#') || (text.size() != 7 && text.size() != 9)) {
    return std::nullopt;
  }
  std::array<float, 4> channels{0.0F, 0.0F, 0.0F, 1.0F};
  const std::size_t count = (text.size() - 1) / 2;
  for (std::size_t i = 0; i < count; ++i) {
    const std::optional<float> channel = ParseChannel(text.substr(1 + (i * 2), 2));
    if (!channel) {
      return std::nullopt;
    }
    channels.at(i) = *channel;
  }
  return Color4{channels[0], channels[1], channels[2], channels[3]};
}

}  // namespace dsb::describe
