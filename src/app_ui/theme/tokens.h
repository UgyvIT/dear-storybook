#pragma once

// The workbench's design tokens (section 5.2 of the design): colours, sizes and type. Panels
// and widgets draw with these instead of literal values, so the two chrome themes and HiDPI
// scaling apply everywhere at once.

#include <algorithm>
#include <optional>
#include <string_view>

#include <imgui.h>

namespace dsb::app_ui {

/// The workbench's own look. It is independent of the theme the stories are drawn in, so a
/// light component can be reviewed in a dark workbench and the other way round.
enum class ChromeTheme { kDark, kLight };

/// "dark" or "light".
[[nodiscard]] std::string_view ChromeThemeName(ChromeTheme theme) noexcept;
/// The theme named `name`, as ChromeThemeName spells it.
[[nodiscard]] std::optional<ChromeTheme> ParseChromeTheme(std::string_view name) noexcept;

/// The colour tokens. Quiet, low-saturation surfaces keep the component under review the most
/// colourful thing on screen; one accent marks selection and focus.
struct Palette {
  ImVec4 bg_app;       ///< Window background and the gaps between docked panels.
  ImVec4 bg_panel;     ///< Panel bodies.
  ImVec4 bg_raised;    ///< Popups, cards, toolbar pills.
  ImVec4 bg_sunken;    ///< Inputs, code, the canvas surround.
  ImVec4 bg_hover;     ///< Rows and buttons under the mouse.
  ImVec4 bg_selected;  ///< The selected row: a neutral grey a step beyond bg_hover.
  ImVec4 border_subtle;
  ImVec4 border_strong;
  ImVec4 text_primary;
  ImVec4 text_secondary;
  ImVec4 text_muted;  ///< Hints, captions, counts: at least 3:1 on every surface.
  ImVec4 accent;
  ImVec4 accent_hover;
  ImVec4 text_on_accent;
  ImVec4 success;
  ImVec4 warning;
  ImVec4 danger;
  ImVec4 info;
  ImVec4 checker_a;  ///< The two squares behind a transparent story background.
  ImVec4 checker_b;
  ImVec4 ruler_bg;
  ImVec4 ruler_tick;
  ImVec4 ruler_text;
  ImVec4 shadow;
};

/// The palette of `theme`; static storage.
[[nodiscard]] const Palette& PaletteOf(ChromeTheme theme) noexcept;

/// Sizes in unscaled pixels on the design's 4 px grid; multiply by Tokens::scale when drawing
/// by hand (the ImGui style is scaled once by ApplyTheme).
namespace metrics {
inline constexpr float kWindowPadding = 12.0F;
inline constexpr ImVec2 kItemSpacing{8.0F, 6.0F};
inline constexpr ImVec2 kFramePadding{8.0F, 5.0F};
inline constexpr float kIndent = 16.0F;
inline constexpr float kRadiusControl = 4.0F;  ///< Inputs and buttons.
inline constexpr float kRadiusPanel = 6.0F;    ///< Panels, popups and cards.
inline constexpr float kRadiusPill = 999.0F;   ///< Pills and chips: fully round ends.
inline constexpr float kToolbarHeight = 40.0F;
inline constexpr float kCompactToolbarHeight = 48.0F;  ///< The compact layout's top bar.
inline constexpr float kCanvasToolbarHeight = 32.0F;
inline constexpr float kStatusBarHeight = 24.0F;
inline constexpr float kTreeRowHeight = 26.0F;
inline constexpr float kControlRowHeight = 28.0F;
inline constexpr float kSidebarWidth = 280.0F;
inline constexpr float kSidebarMinWidth = 200.0F;
inline constexpr float kRightPanelWidth = 340.0F;
inline constexpr float kRightPanelMinWidth = 260.0F;
/// The least side of anything a finger taps, with Tokens::touch: rows, buttons, fields.
inline constexpr float kTouchTarget = 44.0F;
}  // namespace metrics

/// Font sizes in unscaled pixels; ImGui applies the DPI scale (style.FontScaleDpi).
namespace type_size {
inline constexpr float kBody = 14.0F;
inline constexpr float kCaption = 12.0F;  ///< Status bar, ruler labels, key hints.
inline constexpr float kTreeRow = 13.0F;
inline constexpr float kHeading1 = 24.0F;
inline constexpr float kHeading2 = 20.0F;
inline constexpr float kHeading3 = 16.0F;
inline constexpr float kMono = 13.0F;
inline constexpr float kIcon = 16.0F;
}  // namespace type_size

/// The type of the Docs and Code tabs, in unscaled pixels like type_size. They are read rather
/// than scanned, so no text in them is smaller than 18 px; their spacing grows in proportion.
namespace prose_size {
inline constexpr float kBody = 21.0F;
inline constexpr float kBodyLineHeight = 34.0F;
inline constexpr float kCode = 18.0F;      ///< Inline code, code blocks, prop names and types.
inline constexpr float kSmall = 18.0F;     ///< The smallest: tables, the path, story names, notes.
inline constexpr float kHeading1 = 36.0F;  ///< The component's name.
inline constexpr float kHeading2 = 28.0F;  ///< The sections: Props, Stories, Usage.
inline constexpr float kHeading3 = 24.0F;  ///< The story's name.
}  // namespace prose_size

/// The workbench's font faces. ImGui 1.92 rasterizes a face at whatever size is pushed with
/// it, so one ImFont per face serves every size of type_size.
struct Fonts {
  ImFont* regular = nullptr;   ///< Inter Regular, with the Lucide icons.
  ImFont* semibold = nullptr;  ///< Inter SemiBold: panel titles, categories, table headers.
  ImFont* mono = nullptr;      ///< JetBrains Mono: code, ids and numbers.
};

/// Everything a panel or widget needs to draw in the workbench's style.
struct Tokens {
  ChromeTheme theme = ChromeTheme::kDark;
  const Palette* colors = &PaletteOf(ChromeTheme::kDark);  ///< Never null.
  Fonts fonts{};
  float scale = 1.0F;  ///< The display's content scale (HiDPI).
  bool touch = false;  ///< Sized for a finger: see Hit and ApplyTheme.

  /// `unscaled` pixels at the current scale.
  [[nodiscard]] float Px(float unscaled) const noexcept { return unscaled * scale; }
  /// The side of something tapped or clicked: `unscaled` pixels, but with touch at least
  /// metrics::kTouchTarget, at the current scale.
  [[nodiscard]] float Hit(float unscaled) const noexcept {
    return Px(touch ? std::max(unscaled, metrics::kTouchTarget) : unscaled);
  }
};

}  // namespace dsb::app_ui
