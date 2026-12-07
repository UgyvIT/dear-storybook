// The design promises readable chrome: 4.5:1 for primary and secondary text, 3:1 for muted
// text, indicators and status colours, on the surfaces they appear on, in both themes.

#include <array>
#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/wcag.h"
#include "theme/apply_theme.h"
#include "theme/color.h"
#include "theme/tokens.h"

namespace dsb::app_ui {
namespace {

using dsb::testing::Contrast;
using dsb::testing::kGraphicContrast;
using dsb::testing::kTextContrast;

using Pick = ImVec4 (*)(const Palette&);

struct Named {
  std::string_view name;
  Pick pick;
};

// `top` blended over the opaque `bottom`, as the GPU shows a translucent fill.
ImVec4 Over(const ImVec4& top, const ImVec4& bottom) {
  const float a = top.w;
  return {(top.x * a) + (bottom.x * (1.0F - a)), (top.y * a) + (bottom.y * (1.0F - a)),
          (top.z * a) + (bottom.z * (1.0F - a)), 1.0F};
}

constexpr std::array kSurfaces{
    Named{"app", [](const Palette& p) { return p.bg_app; }},
    Named{"panel", [](const Palette& p) { return p.bg_panel; }},
    Named{"raised", [](const Palette& p) { return p.bg_raised; }},
    Named{"sunken", [](const Palette& p) { return p.bg_sunken; }},
    Named{"hover", [](const Palette& p) { return p.bg_hover; }},
    Named{"selected", [](const Palette& p) { return Over(p.bg_selected, p.bg_panel); }},
};

constexpr std::array kBodyText{
    Named{"primary", [](const Palette& p) { return p.text_primary; }},
    Named{"secondary", [](const Palette& p) { return p.text_secondary; }},
};

std::string ThemeTestName(const ::testing::TestParamInfo<ChromeTheme>& theme) {
  return std::string(ChromeThemeName(theme.param));
}

void ExpectContrast(ChromeTheme theme, const ImVec4& foreground, const ImVec4& background,
                    double minimum, std::string_view what) {
  EXPECT_GE(Contrast(ToU32(foreground), ToU32(background)), minimum)
      << what << " in the " << ChromeThemeName(theme) << " theme";
}

class TokensContrast : public ::testing::TestWithParam<ChromeTheme> {};

TEST_P(TokensContrast, KeepsBodyTextReadableOnEverySurface) {
  const Palette& p = PaletteOf(GetParam());
  for (const Named& surface : kSurfaces) {
    for (const Named& text : kBodyText) {
      ExpectContrast(GetParam(), text.pick(p), surface.pick(p), kTextContrast,
                     std::string(text.name) + " text on " + std::string(surface.name));
    }
  }
}

TEST_P(TokensContrast, KeepsMutedTextVisibleOffSelection) {
  // Selected rows draw their hints in secondary text: the accent tint leaves muted text under
  // 3:1 in the dark theme.
  const Palette& p = PaletteOf(GetParam());
  for (const Named& surface : kSurfaces) {
    if (surface.name != "selected") {
      ExpectContrast(GetParam(), p.text_muted, surface.pick(p), kGraphicContrast,
                     "muted text on " + std::string(surface.name));
    }
  }
}

TEST_P(TokensContrast, KeepsAccentAndStatusColoursVisible) {
  const ChromeTheme theme = GetParam();
  const Palette& p = PaletteOf(theme);
  ExpectContrast(theme, p.text_on_accent, p.accent, kTextContrast, "text on the accent");
  ExpectContrast(theme, p.text_on_accent, p.accent_hover, kTextContrast,
                 "text on the hovered accent");
  for (const ImVec4& background : {p.bg_panel, p.bg_sunken}) {
    ExpectContrast(theme, p.accent, background, kGraphicContrast, "the accent");  // focus rings
  }
  // Status colours mark log levels, badges and banners, which sit on panels and cards.
  for (const ImVec4& background : {p.bg_panel, p.bg_raised}) {
    ExpectContrast(theme, p.success, background, kGraphicContrast, "success");
    ExpectContrast(theme, p.warning, background, kGraphicContrast, "warning");
    ExpectContrast(theme, p.danger, background, kGraphicContrast, "danger");
    ExpectContrast(theme, p.info, background, kGraphicContrast, "info");
  }
  ExpectContrast(theme, p.ruler_text, p.ruler_bg, kGraphicContrast, "ruler labels");
}

// Dear ImGui draws the check mark on a checked box, on one hovered or held (whether checked or
// not), and on a radio button's frame; the Controls panel draws its "modified" dot with it, on
// the panel.
TEST_P(TokensContrast, KeepsTheCheckMarkVisibleWhereverItIsDrawn) {
  const ChromeTheme theme = GetParam();
  ImGuiStyle style;
  ApplyColors(PaletteOf(theme), style);
  const ImVec4& mark = style.Colors[ImGuiCol_CheckMark];
  for (const ImGuiCol background :
       {ImGuiCol_CheckboxSelectedBg, ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered,
        ImGuiCol_FrameBgActive, ImGuiCol_WindowBg}) {
    ExpectContrast(theme, mark, style.Colors[background], kGraphicContrast,
                   std::string("the check mark on ") + ImGui::GetStyleColorName(background));
  }
}

INSTANTIATE_TEST_SUITE_P(Themes, TokensContrast,
                         ::testing::Values(ChromeTheme::kDark, ChromeTheme::kLight), ThemeTestName);

}  // namespace
}  // namespace dsb::app_ui
