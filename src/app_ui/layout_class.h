#pragma once

#include <cstdint>
#include <string_view>

#include <imgui.h>

namespace dsb::app_ui {

/// How the workbench arranges its panels. kDesktop: docked side by side. kCompact: one view at a
/// time, picked in a bottom bar, for phones and narrow windows.
enum class LayoutClass : std::uint8_t { kDesktop, kCompact };

/// Below this width, in unscaled pixels, the docked panels leave the canvas too little room:
/// the sidebar and the right panel take 620 pixels together, so even here the canvas has only
/// 340 left.
inline constexpr float kCompactWidth = 960.0F;
/// With touch, the panels also need more height: compact below this one too, such as a phone
/// held sideways.
inline constexpr float kCompactTouchHeight = 560.0F;

/// The layout for a window of `size` unscaled pixels (its pixels over the interface scale), used
/// with touch or not.
[[nodiscard]] LayoutClass ClassifyLayout(ImVec2 size, bool touch) noexcept;

/// "desktop" or "compact".
[[nodiscard]] std::string_view LayoutClassName(LayoutClass layout) noexcept;

}  // namespace dsb::app_ui
