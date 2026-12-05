#pragma once

#include <cstdint>

#include <imgui.h>

namespace dsb::app_ui {

/// A colour as the design tokens write it, 0xRRGGBB, with an alpha from 0 to 1.
[[nodiscard]] constexpr ImVec4 Hex(std::uint32_t rgb, float alpha = 1.0F) {
  constexpr float kMax = 255.0F;
  return {static_cast<float>((rgb >> 16U) & 0xFFU) / kMax,
          static_cast<float>((rgb >> 8U) & 0xFFU) / kMax, static_cast<float>(rgb & 0xFFU) / kMax,
          alpha};
}

/// `color` with its alpha replaced.
[[nodiscard]] constexpr ImVec4 WithAlpha(ImVec4 color, float alpha) {
  color.w = alpha;
  return color;
}

/// `color` packed for ImDrawList calls.
[[nodiscard]] inline ImU32 ToU32(const ImVec4& color) {
  return ImGui::ColorConvertFloat4ToU32(color);
}

}  // namespace dsb::app_ui
