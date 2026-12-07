#include "background.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string_view>

namespace dsb::harness {
namespace {

std::uint8_t ToByte(float channel) {
  return static_cast<std::uint8_t>(std::lround(std::clamp(channel, 0.0F, 1.0F) * 255.0F));
}

std::uint8_t Channel(std::uint32_t packed, unsigned shift) {
  return static_cast<std::uint8_t>((packed >> shift) & 0xFFU);
}

const ImVec4& StyleColour(std::string_view zone, const ImGuiStyle& style) {
  if (zone == "sunken") {
    return style.Colors[ImGuiCol_FrameBg];
  }
  if (zone == "frame") {
    return style.Colors[ImGuiCol_PopupBg];
  }
  return style.Colors[ImGuiCol_WindowBg];
}

}  // namespace

bool IsTransparentZone(std::string_view zone) noexcept {
  return zone == "transparent";
}

Rgba8 BackgroundColour(std::string_view zone, const HostAdapter& adapter, const ImGuiStyle& style) {
  if (IsTransparentZone(zone)) {
    return {.r = 0, .g = 0, .b = 0, .a = 0};
  }
  if (const std::optional<std::uint32_t> packed = adapter.BackgroundColor(zone)) {
    return {.r = Channel(*packed, IM_COL32_R_SHIFT),
            .g = Channel(*packed, IM_COL32_G_SHIFT),
            .b = Channel(*packed, IM_COL32_B_SHIFT),
            .a = 255};
  }
  const ImVec4& colour = StyleColour(zone, style);
  return {.r = ToByte(colour.x), .g = ToByte(colour.y), .b = ToByte(colour.z), .a = 255};
}

}  // namespace dsb::harness
