#include "dsb/core/mode.h"

#include <vector>

#include <gtest/gtest.h>

namespace dsb {
namespace {

TEST(Viewport, IsAutoOnlyWithoutASize) {
  EXPECT_TRUE(Viewport{}.IsAuto());
  EXPECT_FALSE((Viewport{.width = 390, .height = 844, .preset = "phone"}).IsAuto());
}

TEST(Mode, DefaultsToDarkNormalAtFullScale) {
  const Mode mode;
  EXPECT_EQ(mode.theme, "dark");
  EXPECT_EQ(mode.density, "normal");
  EXPECT_EQ(mode.accent, "default");
  EXPECT_EQ(mode.locale, "en");
  EXPECT_EQ(mode.scale_percent, 100);
  EXPECT_TRUE(mode.viewport.IsAuto());
  EXPECT_FALSE(mode.reduced_motion);
}

TEST(Mode, ComparesEveryAxis) {
  Mode a;
  Mode b;
  EXPECT_EQ(a, b);
  b.viewport.width = 1;
  EXPECT_NE(a, b);
  b = a;
  b.reduced_motion = true;
  EXPECT_NE(a, b);
}

TEST(DefaultViewportPresets, OffersTheFourDeviceSizes) {
  const std::vector<Viewport> presets = DefaultViewportPresets();
  ASSERT_EQ(presets.size(), 4U);
  EXPECT_EQ(presets[0], (Viewport{.width = 390, .height = 844, .preset = "phone"}));
  EXPECT_EQ(presets[3].preset, "desktop");
}

TEST(ModeSpace, FindsViewportPresetsIgnoringCase) {
  const ModeSpace space;
  const Viewport* tablet = space.FindViewport("Tablet");
  ASSERT_NE(tablet, nullptr);
  EXPECT_EQ(tablet->width, 820);
  EXPECT_EQ(space.FindViewport("watch"), nullptr);
}

TEST(ValidateMode, AcceptsTheDefaultModeAndCustomSizes) {
  const ModeSpace space;
  EXPECT_TRUE(ValidateMode(Mode{}, space));
  Mode custom;
  custom.scale_percent = 175;  // not a picker suggestion, still valid
  custom.viewport = {.width = 300, .height = 200};
  EXPECT_TRUE(ValidateMode(custom, space));
}

TEST(ValidateMode, NamesTheAxisAndSuggestsAValue) {
  Mode mode;
  mode.theme = "drak";
  const Expected<void> result = ValidateMode(mode, ModeSpace{});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().message,
            "Unknown theme 'drak'; did you mean 'dark'? (valid: dark, light)");
  EXPECT_EQ(result.error().context, "theme");
}

TEST(ValidateMode, ChecksEveryNamedAxis) {
  const ModeSpace space;
  Mode density;
  density.density = "dense";
  EXPECT_FALSE(ValidateMode(density, space));
  Mode accent;
  accent.accent = "violet";
  EXPECT_FALSE(ValidateMode(accent, space));
  Mode locale;
  locale.locale = "hu";
  EXPECT_FALSE(ValidateMode(locale, space));
}

TEST(DefaultMode, IsTheDefaultModeForTheDefaultSpace) {
  EXPECT_EQ(DefaultMode(ModeSpace{}), Mode{});
}

TEST(DefaultMode, TakesTheHostsFirstNameWhereTheHostLacksTheDefault) {
  ModeSpace space;
  space.themes = {"day", "night"};
  space.accents = {"brand"};
  space.densities = {"cozy", "normal"};  // offers Mode{}'s density, which is kept
  const Mode mode = DefaultMode(space);
  EXPECT_EQ(mode.theme, "day");
  EXPECT_EQ(mode.accent, "brand");
  EXPECT_EQ(mode.density, "normal");
  EXPECT_EQ(mode.locale, "en");
  EXPECT_TRUE(ValidateMode(mode, space));
}

// A host that lists nothing on an axis does not vary it: Mode{}'s value is the one it holds.
TEST(ValidateMode, TakesAnAxisTheHostListsNothingOnAsHoldingTheDefault) {
  ModeSpace space;
  space.locales = {};
  EXPECT_TRUE(ValidateMode(DefaultMode(space), space));
  Mode french;
  french.locale = "fr";
  const Expected<void> valid = ValidateMode(french, space);
  ASSERT_FALSE(valid);
  EXPECT_EQ(valid.error().message, "Unknown locale 'fr' (valid: en)");
}

TEST(ValidateMode, RejectsOutOfBoundsNumbers) {
  const ModeSpace space;
  Mode tiny;
  tiny.scale_percent = 10;
  EXPECT_FALSE(ValidateMode(tiny, space));
  Mode huge;
  huge.viewport = {.width = 100000, .height = 10};
  EXPECT_FALSE(ValidateMode(huge, space));
  Mode half;
  half.viewport = {.width = 100, .height = 0};
  EXPECT_FALSE(ValidateMode(half, space));
}

}  // namespace
}  // namespace dsb
