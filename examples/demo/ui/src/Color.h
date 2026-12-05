#pragma once

#include <cstdint>

#include <imgui.h>

namespace demo::ui::detail {

/// An opaque sRGB colour as design tools write it: 0xRRGGBB.
using Rgb = std::uint32_t;

/// `rgb` as a packed, opaque Dear ImGui colour.
[[nodiscard]] constexpr ImU32 Opaque(Rgb rgb) noexcept {
  const auto channel = [rgb](unsigned shift) -> ImU32 { return (rgb >> shift) & 0xFFU; };
  return (channel(16U) << IM_COL32_R_SHIFT) | (channel(8U) << IM_COL32_G_SHIFT)
         | (channel(0U) << IM_COL32_B_SHIFT) | (0xFFU << IM_COL32_A_SHIFT);
}

/// `top` laid over the opaque `bottom` at `opacity` (0 to 1), as one opaque colour.
[[nodiscard]] ImU32 Mix(ImU32 top, ImU32 bottom, float opacity) noexcept;

}  // namespace demo::ui::detail
