#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>

#include <gtest/gtest.h>
#include <imgui.h>

#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

ImVec4 Get(const ImGuiStyle& style, ImGuiCol color) {
  return std::span(style.Colors)[static_cast<std::size_t>(color)];
}

bool SameColor(const ImVec4& actual, ImU32 expected) {
  return ImGui::ColorConvertFloat4ToU32(actual) == expected;
}

ImGuiStyle Styled(const Theme& theme) {
  ImGuiStyle style;
  ApplyImGuiStyle(theme, style);
  return style;
}

TEST(ThemeStyle, SetsEveryStyleColour) {
  ImGuiStyle style;
  const float nan = std::numeric_limits<float>::quiet_NaN();
  std::ranges::fill(style.Colors, ImVec4(nan, nan, nan, nan));
  ApplyImGuiStyle(MakeTheme(), style);
  for (int i = 0; i < ImGuiCol_COUNT; ++i) {
    const ImVec4 color = Get(style, i);
    EXPECT_FALSE(std::isnan(color.x) || std::isnan(color.w)) << ImGui::GetStyleColorName(i);
  }
}

TEST(ThemeStyle, MapsSurfacesTextAndFocus) {
  const Theme theme = MakeTheme({.scheme = ColorScheme::Light, .accent = Accent::Teal});
  const ImGuiStyle style = Styled(theme);
  EXPECT_TRUE(SameColor(Get(style, ImGuiCol_WindowBg), theme.colors.surface));
  EXPECT_TRUE(SameColor(Get(style, ImGuiCol_PopupBg), theme.colors.raised));
  EXPECT_TRUE(SameColor(Get(style, ImGuiCol_FrameBg), theme.colors.sunken));
  EXPECT_TRUE(SameColor(Get(style, ImGuiCol_Text), theme.colors.text));
  EXPECT_TRUE(SameColor(Get(style, ImGuiCol_NavCursor), theme.colors.accent.focusRing));
}

// Stock tabs follow the neutral design rule too: the selected one stands out by its fill, with
// no coloured strip across its top in any accent.
TEST(ThemeStyle, DrawsNoStripOverTheSelectedTab) {
  const ImGuiStyle style = Styled(MakeTheme({.accent = Accent::Blue}));
  EXPECT_EQ(style.TabBarOverlineSize, 0.0F);
  EXPECT_EQ(Get(style, ImGuiCol_TabSelectedOverline).w, 0.0F);
  EXPECT_EQ(Get(style, ImGuiCol_TabDimmedSelectedOverline).w, 0.0F);
}

TEST(ThemeStyle, ScalesFontsWithTheTheme) {
  const ImGuiStyle style = Styled(MakeTheme({.scale = 1.5F}));
  EXPECT_EQ(style.FontSizeBase, 14.0F);
  EXPECT_EQ(style.FontScaleMain, 1.5F);
}

TEST(ThemeStyle, GivesStockFramesTheHeightOfMediumControls) {
  for (const Density density : {Density::Compact, Density::Normal, Density::Spacious}) {
    const Theme theme = MakeTheme({.density = density});
    const ImGuiStyle style = Styled(theme);
    EXPECT_EQ(style.FontSizeBase + (2.0F * style.FramePadding.y),
              theme.metrics.ForSize(Size::Medium).height);
  }
}

TEST(ThemeStyle, OutlinesStockFramesOnlyInHighContrast) {
  EXPECT_EQ(Styled(MakeTheme({.scheme = ColorScheme::HighContrast})).FrameBorderSize, 2.0F);
  EXPECT_EQ(Styled(MakeTheme({.scheme = ColorScheme::Dark})).FrameBorderSize, 0.0F);
}

TEST(CurrentTheme, FollowsSetTheme) {
  const Theme previous = CurrentTheme();
  SetTheme(MakeTheme({.scheme = ColorScheme::Light, .density = Density::Compact}));
  EXPECT_EQ(CurrentTheme().options.scheme, ColorScheme::Light);
  EXPECT_EQ(CurrentTheme().metrics.ForSize(Size::Medium).height, 28.0F);
  SetTheme(previous);
  EXPECT_EQ(CurrentTheme().options.scheme, previous.options.scheme);
}

}  // namespace
}  // namespace demo::ui
