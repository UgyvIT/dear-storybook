#pragma once

#include <string_view>

#include <imgui.h>

#include "dsb/core/host_adapter.h"
#include "dsb/image/image.h"

namespace dsb::harness {

/// Whether the zone leaves the canvas transparent.
[[nodiscard]] bool IsTransparentZone(std::string_view zone) noexcept;

/// The colour a background zone clears the canvas with: transparent black for "transparent",
/// otherwise the adapter's colour for the zone, else the style's ("sunken": FrameBg, "frame":
/// PopupBg, anything else: WindowBg). Always opaque except for "transparent".
[[nodiscard]] Rgba8 BackgroundColour(std::string_view zone, const HostAdapter& adapter,
                                     const ImGuiStyle& style);

}  // namespace dsb::harness
