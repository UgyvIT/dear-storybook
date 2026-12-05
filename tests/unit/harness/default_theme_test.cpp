#include "default_theme.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "default_palette.h"

namespace dsb::harness {
namespace {

// WCAG 2.x relative luminance and contrast ratio.
double Linear(float channel) {
  const double c = channel;
  return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double Luminance(const ImVec4& colour) {
  return (0.2126 * Linear(colour.x)) + (0.7152 * Linear(colour.y)) + (0.0722 * Linear(colour.z));
}

double Contrast(const ImVec4& a, const ImVec4& b) {
  const double first = Luminance(a);
  const double second = Luminance(b);
  return (std::max(first, second) + 0.05) / (std::min(first, second) + 0.05);
}

// `top` composited over the opaque `bottom`.
ImVec4 Over(const ImVec4& top, const ImVec4& bottom) {
  const auto mix = [&](float t, float b) { return (t * top.w) + (b * (1.0F - top.w)); };
  return {mix(top.x, bottom.x), mix(top.y, bottom.y), mix(top.z, bottom.z), 1.0F};
}

std::pair<float, float> Pair(const ImVec2& value) {
  return {value.x, value.y};
}

struct ThemeCase {
  std::string_view theme;
  std::string_view accent;
};

std::vector<ThemeCase> AllThemeCases() {
  std::vector<ThemeCase> cases;
  for (const std::string_view theme : PaletteThemes()) {
    for (const std::string_view accent : PaletteAccents()) {
      cases.push_back({theme, accent});
    }
  }
  return cases;
}

std::string ThemeCaseName(const ::testing::TestParamInfo<ThemeCase>& info) {
  return std::string(info.param.theme) + "_" + std::string(info.param.accent);
}

class EveryPalette : public ::testing::TestWithParam<ThemeCase> {
 protected:
  [[nodiscard]] static ThemePalette Palette() {
    return ResolvePalette(GetParam().theme, GetParam().accent);
  }

  [[nodiscard]] static ImGuiStyle Styled() {
    ImGuiStyle style;
    ApplyPalette(Palette(), style);
    return style;
  }

  static ImVec4 Get(const ImGuiStyle& style, ImGuiCol colour) {
    return std::span(style.Colors)[static_cast<std::size_t>(colour)];
  }

  static ImVec4 OnSurface(const ImGuiStyle& style, ImGuiCol colour) {
    return Over(Get(style, colour), Get(style, ImGuiCol_WindowBg));
  }
};

TEST_P(EveryPalette, SetsEveryStyleColour) {
  ImGuiStyle style;
  const float nan = std::numeric_limits<float>::quiet_NaN();
  std::ranges::fill(style.Colors, ImVec4(nan, nan, nan, nan));
  ApplyPalette(Palette(), style);
  for (int i = 0; i < ImGuiCol_COUNT; ++i) {
    const ImVec4 colour = Get(style, i);
    EXPECT_FALSE(std::isnan(colour.x) || std::isnan(colour.w)) << ImGui::GetStyleColorName(i);
  }
}

TEST_P(EveryPalette, MakesBodyTextReadableOnEverySurface) {
  const ImGuiStyle style = Styled();
  const ImVec4 text = Get(style, ImGuiCol_Text);
  for (const ImGuiCol surface :
       {ImGuiCol_WindowBg, ImGuiCol_PopupBg, ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered,
        ImGuiCol_FrameBgActive, ImGuiCol_Button, ImGuiCol_ButtonHovered, ImGuiCol_ButtonActive,
        ImGuiCol_Header, ImGuiCol_HeaderHovered, ImGuiCol_HeaderActive, ImGuiCol_TableHeaderBg,
        ImGuiCol_Tab, ImGuiCol_TabSelected, ImGuiCol_TextSelectedBg}) {
    EXPECT_GE(Contrast(text, OnSurface(style, surface)), 4.5) << ImGui::GetStyleColorName(surface);
  }
}

TEST_P(EveryPalette, MakesLinksAndSecondaryTextReadable) {
  const ImGuiStyle style = Styled();
  const ImVec4 surface = Get(style, ImGuiCol_WindowBg);
  EXPECT_GE(Contrast(Get(style, ImGuiCol_TextLink), surface), 4.5);
  EXPECT_GE(Contrast(Get(style, ImGuiCol_TextDisabled), surface), 3.0);
}

// WCAG 1.4.11: the parts that show a control's state need 3:1 against what surrounds them.
TEST_P(EveryPalette, MakesStateMarksStandOut) {
  const ImGuiStyle style = Styled();
  const ImVec4 frame = Get(style, ImGuiCol_FrameBg);
  const ImVec4 checked = Over(Get(style, ImGuiCol_CheckboxSelectedBg), frame);
  EXPECT_GE(Contrast(Get(style, ImGuiCol_CheckMark), frame), 3.0);
  EXPECT_GE(Contrast(Get(style, ImGuiCol_CheckMark), checked), 3.0);
  EXPECT_GE(Contrast(Get(style, ImGuiCol_SliderGrab), frame), 3.0);
  EXPECT_GE(Contrast(Get(style, ImGuiCol_PlotHistogram), frame), 3.0);
  EXPECT_GE(Contrast(Get(style, ImGuiCol_NavCursor), Get(style, ImGuiCol_WindowBg)), 3.0);
}

INSTANTIATE_TEST_SUITE_P(DefaultTheme, EveryPalette, ::testing::ValuesIn(AllThemeCases()),
                         ThemeCaseName);

TEST(DefaultPalette, OffersTwoThemesAndFiveAccents) {
  EXPECT_EQ(std::vector<std::string_view>(PaletteThemes().begin(), PaletteThemes().end()),
            (std::vector<std::string_view>{"dark", "light"}));
  EXPECT_EQ(PaletteAccents().size(), 5U);
  EXPECT_EQ(PaletteAccents().front(), "default");
}

TEST(DefaultPalette, GivesEveryAccentItsOwnColour) {
  for (const std::string_view theme : PaletteThemes()) {
    std::vector<Rgb> accents;
    for (const std::string_view accent : PaletteAccents()) {
      accents.push_back(ResolvePalette(theme, accent).accent);
    }
    std::ranges::sort(accents);
    EXPECT_EQ(std::ranges::adjacent_find(accents), accents.end()) << theme;
  }
}

TEST(DefaultPalette, FallsBackOnEachAxisAlone) {
  EXPECT_EQ(ResolvePalette("sepia", "teal"), ResolvePalette("dark", "teal"));
  EXPECT_EQ(ResolvePalette("light", "neon"), ResolvePalette("light", "default"));
  EXPECT_NE(ResolvePalette("light", "default"), ResolvePalette("dark", "default"));
}

TEST(DefaultMetrics, PutsNormalDensityOnTheGrid) {
  ImGuiStyle style;
  ApplyMetrics(1.0F, style);
  EXPECT_EQ(Pair(style.WindowPadding), Pair(ImVec2(12.0F, 12.0F)));
  EXPECT_EQ(Pair(style.FramePadding), Pair(ImVec2(8.0F, 5.0F)));
  EXPECT_EQ(Pair(style.ItemSpacing), Pair(ImVec2(8.0F, 6.0F)));
  EXPECT_EQ(style.FrameRounding, 4.0F);
  EXPECT_EQ(style.FrameBorderSize, 1.0F);
}

ImGuiStyle WithDensity(std::string_view density) {
  ImGuiStyle style;
  ApplyMetrics(DensityFactor(density), style);
  return style;
}

TEST(DefaultMetrics, ScalesPaddingsByDensity) {
  const ImGuiStyle compact = WithDensity("compact");
  const ImGuiStyle spacious = WithDensity("spacious");
  EXPECT_EQ(Pair(compact.WindowPadding), Pair(ImVec2(9.0F, 9.0F)));
  EXPECT_EQ(Pair(compact.FramePadding), Pair(ImVec2(6.0F, 4.0F)));
  EXPECT_EQ(Pair(spacious.WindowPadding), Pair(ImVec2(15.0F, 15.0F)));
  EXPECT_EQ(Pair(spacious.ItemSpacing), Pair(ImVec2(10.0F, 8.0F)));
  EXPECT_EQ(compact.FrameRounding, spacious.FrameRounding);  // only spacing changes
}

TEST(DefaultMetrics, RoundsScaledPaddingsToWholePixels) {
  const ImGuiStyle compact = WithDensity("compact");
  const ImGuiStyle spacious = WithDensity("spacious");
  for (const float value : {compact.ItemSpacing.y, compact.ItemInnerSpacing.x,
                            spacious.FramePadding.y, spacious.CellPadding.y}) {
    EXPECT_EQ(value, std::round(value));
  }
}

TEST(DensityFactor, MapsTheDensityNames) {
  EXPECT_EQ(DensityFactor("compact"), 0.75F);
  EXPECT_EQ(DensityFactor("normal"), 1.0F);
  EXPECT_EQ(DensityFactor("spacious"), 1.25F);
  EXPECT_EQ(DensityFactor("unknown"), 1.0F);
}

}  // namespace
}  // namespace dsb::harness
