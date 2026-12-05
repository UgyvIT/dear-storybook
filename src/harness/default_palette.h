#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace dsb::harness {

/// An opaque colour, 0xRRGGBB.
using Rgb = std::uint32_t;

/// The colours every ImGui style colour of the default theme is derived from (see
/// ApplyPalette). The neutrals are the workbench's own tokens.
struct ThemePalette {
  bool dark = true;  ///< Selects the overlay strengths, which differ by background.
  Rgb surface = 0;   ///< Window background.
  Rgb raised = 0;    ///< Popups, menus, title bars.
  Rgb frame = 0;     ///< Input fields, sliders, checkboxes.
  Rgb frame_hovered = 0;
  Rgb frame_active = 0;
  Rgb control = 0;  ///< Buttons, table headers, tabs.
  Rgb control_hovered = 0;
  Rgb border = 0;         ///< Separators, inner table borders.
  Rgb border_strong = 0;  ///< Frame, popup and outer table outlines.
  Rgb text = 0;
  Rgb text_muted = 0;  ///< Disabled and secondary text.
  Rgb accent = 0;      ///< Check marks, grabs, selection, focus, links.
  Rgb accent_hovered = 0;

  bool operator==(const ThemePalette&) const = default;
};

/// "dark", "light".
[[nodiscard]] std::span<const std::string_view> PaletteThemes() noexcept;
/// "default", "violet", "teal", "amber", "rose".
[[nodiscard]] std::span<const std::string_view> PaletteAccents() noexcept;

/// The palette of `theme` with `accent`. An unknown name falls back to the first of its kind
/// (dark, default), each axis on its own.
[[nodiscard]] ThemePalette ResolvePalette(std::string_view theme, std::string_view accent) noexcept;

}  // namespace dsb::harness
