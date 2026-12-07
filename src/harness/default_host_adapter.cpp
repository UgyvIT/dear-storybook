#include "dsb/harness/default_host_adapter.h"

#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "dsb/harness/default_fonts.h"

#include "canvas_layout.h"
#include "default_palette.h"
#include "default_theme.h"

namespace dsb::harness {
namespace {

std::vector<std::string> ToStrings(std::span<const std::string_view> names) {
  return {names.begin(), names.end()};
}

}  // namespace

void DefaultHostAdapter::ApplyMode(const Mode& mode) {
  // A fresh style each time: ApplyMode runs again on the same context when the mode changes.
  ImGuiStyle style;
  ApplyMetrics(DensityFactor(mode.density), style);
  ApplyPalette(ResolvePalette(mode.theme, mode.accent), style);
  const float scale = ModeScale(mode);
  style.ScaleAllSizes(scale);
  style.FontSizeBase = kDefaultFontSize;
  style.FontScaleMain = scale;
  ImGui::GetStyle() = style;
}

void DefaultHostAdapter::LoadFonts(float /*scale*/) {
  ImFontAtlas& atlas = *ImGui::GetIO().Fonts;
  if (FindDefaultFont(atlas, DefaultFont::kBody) == nullptr) {
    AddDefaultFonts(atlas);
  }
}

ModeSpace DefaultHostAdapter::Modes() const {
  ModeSpace modes;
  modes.themes = ToStrings(PaletteThemes());
  modes.accents = ToStrings(PaletteAccents());
  modes.densities = {"compact", "normal", "spacious"};
  modes.locales = {"en"};
  return modes;
}

ImFont* DefaultHostAdapter::Font(DefaultFont font) {
  return FindDefaultFont(*ImGui::GetIO().Fonts, font);
}

}  // namespace dsb::harness
