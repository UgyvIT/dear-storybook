#include <algorithm>
#include <array>
#include <cstddef>
#include <ios>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "demo/ui/Theme.h"
#include "support/wcag.h"

namespace demo::ui {
namespace {

using dsb::testing::Contrast;
using dsb::testing::kGraphicContrast;
using dsb::testing::kTextContrast;

constexpr std::array kSchemes{ColorScheme::Dark, ColorScheme::Light, ColorScheme::HighContrast};
constexpr std::array kAccents{Accent::Mono, Accent::Blue, Accent::Teal, Accent::Violet};
constexpr std::array kTones{Tone::Neutral, Tone::Info, Tone::Success, Tone::Warning, Tone::Danger};

struct PaletteCase {
  ColorScheme scheme;
  Accent accent;
};

std::vector<PaletteCase> AllPaletteCases() {
  std::vector<PaletteCase> cases;
  cases.reserve(kSchemes.size() * kAccents.size());
  for (const ColorScheme scheme : kSchemes) {
    for (const Accent accent : kAccents) {
      cases.push_back({scheme, accent});
    }
  }
  return cases;
}

std::string PaletteCaseName(const ::testing::TestParamInfo<PaletteCase>& info) {
  constexpr std::array<const char*, 3> kSchemeNames{"Dark", "Light", "HighContrast"};
  constexpr std::array<const char*, 4> kAccentNames{"Mono", "Blue", "Teal", "Violet"};
  return std::string(kSchemeNames.at(static_cast<std::size_t>(info.param.scheme)))
         + kAccentNames.at(static_cast<std::size_t>(info.param.accent));
}

class EveryPalette : public ::testing::TestWithParam<PaletteCase> {
 protected:
  [[nodiscard]] static Palette Colors() {
    return MakeTheme({.scheme = GetParam().scheme, .accent = GetParam().accent}).colors;
  }
};

TEST_P(EveryPalette, MakesTextReadableOnEveryBackground) {
  const Palette c = Colors();
  for (const ImU32 background : {c.surface, c.raised, c.sunken, c.control, c.controlHovered,
                                 c.controlActive, c.subtleHovered, c.subtleActive}) {
    EXPECT_GE(Contrast(c.text, background), kTextContrast);
    EXPECT_GE(Contrast(c.textSecondary, background), kTextContrast);
  }
  EXPECT_GE(Contrast(c.textMuted, c.surface), kGraphicContrast);
}

TEST_P(EveryPalette, MakesAccentTextReadable) {
  const AccentColors& a = Colors().accent;
  for (const ImU32 fill : {a.fill, a.fillHovered, a.fillActive}) {
    EXPECT_GE(Contrast(a.onFill, fill), kTextContrast);
  }
  const Palette c = Colors();
  for (const ImU32 background : {c.surface, c.subtleHovered, c.subtleActive}) {
    EXPECT_GE(Contrast(a.text, background), kTextContrast);
  }
}

TEST_P(EveryPalette, MakesTheFocusRingStandOut) {
  const Palette c = Colors();
  EXPECT_GE(Contrast(c.accent.focusRing, c.surface), kGraphicContrast);
}

// A track is visible on the surface, and the accent filling it stands apart from it; the value
// itself is also printed, so the fill need not reach 3:1.
TEST_P(EveryPalette, SetsTracksApartFromTheSurfaceAndTheirFill) {
  const Palette c = Colors();
  EXPECT_GE(Contrast(c.track, c.surface), 1.25);
  EXPECT_GE(Contrast(c.accent.fill, c.track), 2.0);
}

TEST_P(EveryPalette, MakesToneTextReadableOnTheSurfaceAndItsTint) {
  const Palette c = Colors();
  for (const Tone tone : kTones) {
    const ToneColors& t = c.ForTone(tone);
    EXPECT_GE(Contrast(t.text, c.surface), kTextContrast) << static_cast<int>(tone);
    EXPECT_GE(Contrast(t.text, t.soft), kTextContrast) << static_cast<int>(tone);
    for (const ImU32 solid : {t.solid, t.solidHovered, t.solidActive}) {
      EXPECT_GE(Contrast(t.onSolid, solid), kTextContrast) << static_cast<int>(tone);
    }
  }
}

// Alerts write their title and message in the neutral text colours on the tone's tint.
TEST_P(EveryPalette, MakesNeutralTextReadableOnToneTints) {
  const Palette c = Colors();
  for (const Tone tone : kTones) {
    EXPECT_GE(Contrast(c.text, c.ForTone(tone).soft), kTextContrast) << static_cast<int>(tone);
    EXPECT_GE(Contrast(c.textSecondary, c.ForTone(tone).soft), kTextContrast)
        << static_cast<int>(tone);
  }
}

TEST_P(EveryPalette, MakesToneIndicatorsStandOut) {
  const Palette c = Colors();
  for (const Tone tone : kTones) {
    const ToneColors& t = c.ForTone(tone);
    EXPECT_GE(Contrast(t.indicator, c.surface), kGraphicContrast) << static_cast<int>(tone);
    EXPECT_GE(Contrast(t.indicator, t.soft), kGraphicContrast) << static_cast<int>(tone);
  }
}

TEST_P(EveryPalette, UsesOnlyOpaqueColours) {
  const Palette c = Colors();
  std::vector<ImU32> colors{c.surface,   c.raised,      c.border,          c.borderStrong,
                            c.textMuted, c.accent.fill, c.accent.focusRing};
  for (const ToneColors& t : c.tones) {
    colors.insert(colors.end(), {t.indicator, t.text, t.soft, t.border, t.solid, t.onSolid});
  }
  for (const ImU32 color : colors) {
    EXPECT_EQ((color >> IM_COL32_A_SHIFT) & 0xFFU, 0xFFU);
  }
}

// Shadows are the one translucent role: pure black, so they darken without tinting, and
// faint enough that the surface still shows through.
TEST_P(EveryPalette, CastsTranslucentBlackShadows) {
  const ImU32 shadow = Colors().shadow;
  const ImU32 alpha = (shadow >> IM_COL32_A_SHIFT) & 0xFFU;
  EXPECT_EQ(shadow & ~(0xFFU << IM_COL32_A_SHIFT), 0U);
  EXPECT_GT(alpha, 0U);
  EXPECT_LT(alpha, 0xFFU);
}

INSTANTIATE_TEST_SUITE_P(Theme, EveryPalette, ::testing::ValuesIn(AllPaletteCases()),
                         PaletteCaseName);

TEST(ThemePalette, OutlinesControlsAtThreeToOneInHighContrast) {
  const Palette c = MakeTheme({.scheme = ColorScheme::HighContrast}).colors;
  EXPECT_GE(Contrast(c.borderStrong, c.surface), kGraphicContrast);
  for (const Tone tone : kTones) {
    EXPECT_GE(Contrast(c.ForTone(tone).border, c.surface), kGraphicContrast);
  }
}

TEST(ThemePalette, GivesEveryAccentItsOwnColour) {
  for (const ColorScheme scheme : kSchemes) {
    std::vector<ImU32> fills;
    fills.reserve(kAccents.size());
    for (const Accent accent : kAccents) {
      fills.push_back(MakeTheme({.scheme = scheme, .accent = accent}).colors.accent.fill);
    }
    std::ranges::sort(fills);
    EXPECT_EQ(std::ranges::adjacent_find(fills), fills.end()) << static_cast<int>(scheme);
  }
}

bool IsGrey(ImU32 color) {
  const ImU32 red = (color >> IM_COL32_R_SHIFT) & 0xFFU;
  return red == ((color >> IM_COL32_G_SHIFT) & 0xFFU)
         && red == ((color >> IM_COL32_B_SHIFT) & 0xFFU);
}

// Hue is for the tones: the neutrals, the Neutral tone and the default accent are pure greys.
TEST(ThemePalette, KeepsNeutralsAndTheDefaultAccentFreeOfHue) {
  for (const ColorScheme scheme : kSchemes) {
    const Palette c = MakeTheme({.scheme = scheme}).colors;
    const ToneColors& neutral = c.ForTone(Tone::Neutral);
    const std::vector<ImU32> greys{c.surface,
                                   c.raised,
                                   c.sunken,
                                   c.control,
                                   c.controlHovered,
                                   c.controlActive,
                                   c.subtleHovered,
                                   c.subtleActive,
                                   c.border,
                                   c.borderStrong,
                                   c.track,
                                   c.text,
                                   c.textSecondary,
                                   c.textMuted,
                                   c.accent.fill,
                                   c.accent.fillHovered,
                                   c.accent.fillActive,
                                   c.accent.onFill,
                                   c.accent.text,
                                   c.accent.focusRing,
                                   neutral.indicator,
                                   neutral.text,
                                   neutral.soft,
                                   neutral.border,
                                   neutral.solid,
                                   neutral.onSolid};
    for (const ImU32 color : greys) {
      EXPECT_TRUE(IsGrey(color)) << static_cast<int>(scheme) << ": " << std::hex << color;
    }
  }
}

TEST(ThemePalette, TintsToneBackgroundsTowardsTheTone) {
  const Palette c = MakeTheme({.scheme = ColorScheme::Light}).colors;
  const ToneColors& danger = c.ForTone(Tone::Danger);
  EXPECT_NE(danger.soft, c.surface);
  EXPECT_LT(Contrast(danger.soft, c.surface), Contrast(danger.indicator, c.surface));
}

}  // namespace
}  // namespace demo::ui
