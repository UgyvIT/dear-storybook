#pragma once

#include <imgui.h>

#include "demo/ui/Density.h"
#include "demo/ui/Metrics.h"
#include "demo/ui/Palette.h"

namespace demo::ui {

/// The colour schemes demo::ui ships.
enum class ColorScheme {
  Dark,
  Light,
  HighContrast,  ///< White on black with bright accents and 2 px outlines.
};

/// The colour of primary actions, focus and links. Mono, the default, has no hue: light grey on
/// dark schemes and near-black on light ones, so colour is left to the tones. The hues are there
/// for applications whose brand has one, and for testing components against them.
enum class Accent {
  Mono,
  Blue,
  Teal,
  Violet,
};

/// What a theme is made from.
struct ThemeOptions {
  ColorScheme scheme = ColorScheme::Dark;
  Accent accent = Accent::Mono;
  Density density = Density::Normal;
  float scale = 1.0F;          ///< UI scale: 1.5 for 150 %; clamped to 0.25 .. 4.
  bool reducedMotion = false;  ///< Spinners stand still.
};

/// Fonts from the host's font atlas. demo::ui loads no fonts: the application does, and puts
/// them here. A null font means the current font.
struct ThemeFonts {
  ImFont* regular = nullptr;
  ImFont* semibold = nullptr;  ///< Labels of buttons and other emphasis.
  ImFont* mono = nullptr;
};

/// Everything demo::ui components look like.
struct Theme {
  ThemeOptions options{};
  Palette colors{};
  Metrics metrics{};
  ThemeFonts fonts{};
};

/// The colours and metrics for `options`; the fonts are left empty.
[[nodiscard]] Theme MakeTheme(const ThemeOptions& options = {});

/// Makes `theme` the one components draw with. Like Dear ImGui's current context, the current
/// theme is process-wide: set it again after switching to a context that uses another theme.
void SetTheme(const Theme& theme);

/// The theme components draw with; MakeTheme() until SetTheme is called.
[[nodiscard]] const Theme& CurrentTheme();

/// Overwrites the colours and sizes of `style` from `theme`, so stock Dear ImGui widgets
/// (tooltips, popups, inputs) match demo::ui components. Also sets style.FontSizeBase and
/// style.FontScaleMain, which scale the fonts with the theme.
void ApplyImGuiStyle(const Theme& theme, ImGuiStyle& style);

}  // namespace demo::ui
