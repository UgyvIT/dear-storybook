#include "theme/tokens.h"

#include <optional>
#include <string_view>

#include "dsb/base/strings.h"

#include "theme/palettes.h"

namespace dsb::app_ui {

std::string_view ChromeThemeName(ChromeTheme theme) noexcept {
  return theme == ChromeTheme::kLight ? "light" : "dark";
}

std::optional<ChromeTheme> ParseChromeTheme(std::string_view name) noexcept {
  for (const ChromeTheme theme : {ChromeTheme::kDark, ChromeTheme::kLight}) {
    if (EqualsIgnoreCaseAscii(name, ChromeThemeName(theme))) {
      return theme;
    }
  }
  return std::nullopt;
}

const Palette& PaletteOf(ChromeTheme theme) noexcept {
  return theme == ChromeTheme::kLight ? LightPalette() : DarkPalette();
}

}  // namespace dsb::app_ui
