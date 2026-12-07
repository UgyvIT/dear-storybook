#include <optional>

#include <gtest/gtest.h>

#include "support/imgui_fixture.h"
#include "theme/apply_theme.h"
#include "theme/fonts.h"
#include "theme/tokens.h"

namespace dsb::app_ui {
namespace {

TEST(ChromeTheme, ParsesTheNamesItPrints) {
  for (const ChromeTheme theme : {ChromeTheme::kDark, ChromeTheme::kLight}) {
    EXPECT_EQ(ParseChromeTheme(ChromeThemeName(theme)), theme);
  }
  EXPECT_EQ(ParseChromeTheme("Light"), ChromeTheme::kLight);
  EXPECT_EQ(ParseChromeTheme("sepia"), std::nullopt);
}

TEST(ChromeTheme, HasAPalettePerTheme) {
  EXPECT_NE(&PaletteOf(ChromeTheme::kDark), &PaletteOf(ChromeTheme::kLight));
  EXPECT_LT(PaletteOf(ChromeTheme::kDark).bg_panel.x, PaletteOf(ChromeTheme::kLight).bg_panel.x);
}

TEST(ApplyTheme, UsesTheDesignsSizesAndColours) {
  ImGuiStyle style;
  const Tokens tokens{.theme = ChromeTheme::kLight, .colors = &PaletteOf(ChromeTheme::kLight)};
  ApplyTheme(tokens, style);
  EXPECT_EQ(style.WindowPadding.x, metrics::kWindowPadding);
  EXPECT_EQ(style.FrameRounding, metrics::kRadiusControl);
  EXPECT_EQ(style.WindowBorderSize, 0.0F);
  EXPECT_EQ(style.WindowMenuButtonPosition, ImGuiDir_None);
  const ImVec4& panel = style.Colors[ImGuiCol_WindowBg];
  EXPECT_EQ(panel.x, tokens.colors->bg_panel.x);
  // The selected tab joins its panel; no coloured strip marks it.
  EXPECT_EQ(style.TabBarOverlineSize, 0.0F);
  EXPECT_EQ(style.Colors[ImGuiCol_TabSelected].x, tokens.colors->bg_panel.x);
  EXPECT_EQ(style.Colors[ImGuiCol_TabSelectedOverline].w, 0.0F);
}

TEST(ApplyTheme, ScalesForHighDensityDisplays) {
  ImGuiStyle style;
  ApplyTheme({.scale = 2.0F}, style);
  EXPECT_EQ(style.WindowPadding.x, 2.0F * metrics::kWindowPadding);
  EXPECT_EQ(style.FontScaleDpi, 2.0F);
  ApplyTheme({.scale = 1.0F}, style);  // starts from scratch, so scales never compound
  EXPECT_EQ(style.WindowPadding.x, metrics::kWindowPadding);
}

TEST(WorkbenchFonts, LoadsEachFaceOnce) {
  const testing::ImGuiFixture fixture;
  ImFontAtlas& atlas = *ImGui::GetIO().Fonts;
  const Fonts fonts = LoadFonts(atlas);
  ASSERT_NE(fonts.regular, nullptr);
  EXPECT_NE(fonts.semibold, nullptr);
  EXPECT_NE(fonts.mono, nullptr);
  const int count = atlas.Fonts.Size;
  const Fonts again = LoadFonts(atlas);
  EXPECT_EQ(atlas.Fonts.Size, count);
  EXPECT_EQ(again.regular, fonts.regular);
}

}  // namespace
}  // namespace dsb::app_ui
