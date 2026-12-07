#include "dsb/core/mode_parser.h"

#include <string>
#include <string_view>

#include <gtest/gtest.h>

namespace dsb {
namespace {

Mode Parse(std::string_view text, const ModeSpace& space = {}, const Mode& base = {}) {
  Expected<Mode> mode = ParseMode(text, space, base);
  EXPECT_TRUE(mode) << (mode ? "" : mode.error().ToString());
  return mode ? *mode : Mode{};
}

std::string ErrorOf(std::string_view text, const ModeSpace& space = {}) {
  const Expected<Mode> mode = ParseMode(text, space);
  EXPECT_FALSE(mode) << text;
  return mode ? std::string() : mode.error().message;
}

TEST(ParseMode, ReturnsTheBaseForAnEmptyString) {
  Mode base;
  base.theme = "light";
  EXPECT_EQ(Parse("", {}, base), base);
  EXPECT_EQ(Parse(" , ", {}, base), base);
}

TEST(ParseMode, ReadsTheSpecExample) {
  const Mode mode = Parse("light,compact,125");
  EXPECT_EQ(mode.theme, "light");
  EXPECT_EQ(mode.density, "compact");
  EXPECT_EQ(mode.scale_percent, 125);
}

TEST(ParseMode, AcceptsTokensInAnyOrderAndCase) {
  const Mode mode = Parse(" 150% , Spacious,LIGHT ");
  EXPECT_EQ(mode.theme, "light");  // stored in the space's spelling
  EXPECT_EQ(mode.density, "spacious");
  EXPECT_EQ(mode.scale_percent, 150);
}

TEST(ParseMode, ReadsViewports) {
  EXPECT_EQ(Parse("phone").viewport, (Viewport{.width = 390, .height = 844, .preset = "phone"}));
  EXPECT_EQ(Parse("300x200").viewport, (Viewport{.width = 300, .height = 200}));
  EXPECT_EQ(Parse("300X200").viewport.height, 200);
  Mode base;
  base.viewport = {.width = 10, .height = 10};
  EXPECT_TRUE(Parse("auto", {}, base).viewport.IsAuto());
}

TEST(ParseMode, ReadsMotion) {
  EXPECT_TRUE(Parse("reduced-motion").reduced_motion);
  Mode base;
  base.reduced_motion = true;
  EXPECT_FALSE(Parse("motion", {}, base).reduced_motion);
  EXPECT_TRUE(Parse("motion=reduced").reduced_motion);
  EXPECT_FALSE(Parse("motion=full", {}, base).reduced_motion);
}

TEST(ParseMode, ReadsExplicitAxes) {
  ModeSpace space;
  space.accents = {"default", "violet"};
  space.locales = {"en", "hu"};
  const Mode mode =
      Parse("theme=light,accent=Violet,density=compact,locale=hu,scale=200,viewport=tablet", space);
  EXPECT_EQ(mode.theme, "light");
  EXPECT_EQ(mode.accent, "violet");
  EXPECT_EQ(mode.density, "compact");
  EXPECT_EQ(mode.locale, "hu");
  EXPECT_EQ(mode.scale_percent, 200);
  EXPECT_EQ(mode.viewport.preset, "tablet");
}

// A host whose names share nothing with Mode{}.
ModeSpace OwnNamesSpace() {
  ModeSpace space;
  space.themes = {"day", "night"};
  space.accents = {"brand"};
  space.densities = {"cozy", "roomy"};
  space.locales = {"hu"};
  return space;
}

TEST(ParseMode, StartsFromTheHostsDefaultMode) {
  const Expected<Mode> mode = ParseMode("night,150", OwnNamesSpace());
  ASSERT_TRUE(mode) << mode.error().ToString();
  EXPECT_EQ(mode->theme, "night");
  EXPECT_EQ(mode->accent, "brand");
  EXPECT_EQ(mode->density, "cozy");
  EXPECT_EQ(mode->locale, "hu");
  EXPECT_EQ(mode->scale_percent, 150);
}

TEST(ParseMode, ReadsTheDefaultOfAnAxisTheHostListsNothingOn) {
  ModeSpace space;
  space.accents = {};
  EXPECT_EQ(Parse("accent=default,light", space).accent, "default");
  EXPECT_EQ(Parse("default", space).accent, "default");
}

TEST(ParseMode, AppliesTokensOnTopOfTheBase) {
  Mode base;
  base.density = "compact";
  base.scale_percent = 150;
  const Mode mode = Parse("light", {}, base);
  EXPECT_EQ(mode.theme, "light");
  EXPECT_EQ(mode.density, "compact");
  EXPECT_EQ(mode.scale_percent, 150);
}

TEST(ParseMode, SuggestsTheClosestTokenAndListsTheValidOnes) {
  const std::string message = ErrorOf("drak");
  EXPECT_EQ(message.find("Unknown mode token 'drak'; did you mean 'dark'?"), 0U) << message;
  EXPECT_NE(message.find("themes (dark, light)"), std::string::npos) << message;
  EXPECT_NE(message.find("phone, tablet, laptop, desktop"), std::string::npos) << message;
}

TEST(ParseMode, EndsTheSentenceWhenNoTokenIsClose) {
  const std::string message = ErrorOf("sepia");
  EXPECT_EQ(message.find("Unknown mode token 'sepia'. Valid: themes (dark, light), densities ("),
            0U)
      << message;
}

TEST(ParseMode, AsksToDisambiguateWordsOfSeveralAxes) {
  ModeSpace space;
  space.accents = {"default", "light"};
  EXPECT_EQ(ErrorOf("light", space),
            "'light' could be the theme or the accent; write theme=light or accent=light");
  space.locales = {"en", "light"};
  EXPECT_EQ(ErrorOf("light", space),
            "'light' could be the theme, the accent or the locale; write theme=light, "
            "accent=light or locale=light");
  EXPECT_EQ(Parse("accent=light", space).accent, "light");
}

// A viewport preset, a scale or a motion word that also names a theme, density, accent or
// locale is as ambiguous as a name two of those share; it used to be read as the viewport.
TEST(ParseMode, AsksToDisambiguateAViewportOrMotionWordThatIsAlsoAName) {
  ModeSpace space;
  space.viewports.push_back({.width = 600, .height = 800, .preset = "compact"});
  space.accents = {"default", "auto", "motion"};
  EXPECT_EQ(ErrorOf("light,compact", space),
            "'compact' could be the viewport or the density; write viewport=compact or "
            "density=compact");
  EXPECT_EQ(ErrorOf("auto", space),
            "'auto' could be the viewport or the accent; write viewport=auto or accent=auto");
  EXPECT_EQ(ErrorOf("motion", space),
            "'motion' could be the motion or the accent; write motion=full or accent=motion");
  EXPECT_EQ(Parse("density=compact", space).density, "compact");
  EXPECT_EQ(Parse("viewport=compact", space).viewport.preset, "compact");
}

TEST(ParseMode, AsksToDisambiguateAViewportPresetNamedLikeAScale) {
  ModeSpace space;
  space.viewports.push_back({.width = 1280, .height = 720, .preset = "720"});
  EXPECT_EQ(ErrorOf("720", space),
            "'720' could be the scale or the viewport; write scale=720 or viewport=720");
  EXPECT_EQ(Parse("viewport=720", space).viewport.preset, "720");
}

TEST(ParseMode, AsksToDisambiguateASizeThatIsAlsoAName) {
  ModeSpace space;
  space.accents = {"default", "800x600"};
  EXPECT_EQ(ErrorOf("800x600", space),
            "'800x600' could be the viewport or the accent; write viewport=800x600 or "
            "accent=800x600");
  EXPECT_EQ(Parse("viewport=800x600", space).viewport.width, 800);
  EXPECT_EQ(Parse("accent=800x600", space).accent, "800x600");
}

TEST(ParseMode, RejectsAnAxisGivenTwice) {
  EXPECT_EQ(ErrorOf("dark,light"),
            "'light' sets the theme again (after 'dark'); one mode string "
            "is one mode, use a mode matrix for several");
  EXPECT_FALSE(ParseMode("100,150", {}));
}

TEST(ParseMode, ExplainsBadExplicitValues) {
  EXPECT_EQ(ErrorOf("scale=big"), "'big' is not a scale; write e.g. scale=150");
  EXPECT_EQ(ErrorOf("theme=drak"),
            "Unknown theme 'drak'; did you mean 'dark'? (valid: dark, light)");
  EXPECT_NE(ErrorOf("colour=red").find("Unknown mode axis 'colour'"), std::string::npos);
  EXPECT_NE(ErrorOf("viewport=watch").find("not a viewport"), std::string::npos);
  EXPECT_NE(ErrorOf("motion=slow").find("motion=reduced"), std::string::npos);
}

TEST(ParseMode, ValidatesNumbers) {
  EXPECT_EQ(ErrorOf("5"), "Scale 5% is outside 25%..400%");
  EXPECT_EQ(ErrorOf("9000x10"), "Viewport 9000x10 is outside 1..8192 pixels");
}

// Zero, and numbers too big for an int, are written as numbers too: they get the range, not a
// list of every token the parser knows.
TEST(ParseMode, GivesTheRangeForNumbersNoParseTakes) {
  EXPECT_EQ(ErrorOf("0"), "Scale 0% is outside 25%..400%");
  EXPECT_EQ(ErrorOf("dark,0%"), "Scale 0% is outside 25%..400%");
  EXPECT_EQ(ErrorOf("scale=0"), "Scale 0% is outside 25%..400%");
  EXPECT_EQ(ErrorOf("99999999999"), "Scale 99999999999% is outside 25%..400%");
  EXPECT_EQ(ErrorOf("0x0"), "Viewport 0x0 is outside 1..8192 pixels");
  EXPECT_EQ(ErrorOf("viewport=1280x0"), "Viewport 1280x0 is outside 1..8192 pixels");
  EXPECT_EQ(ErrorOf("99999999999x5"), "Viewport 99999999999x5 is outside 1..8192 pixels");
  EXPECT_NE(ErrorOf("scale=0x0").find("not a scale"), std::string::npos);
  EXPECT_NE(ErrorOf("viewport=0").find("not a viewport"), std::string::npos);
}

TEST(ParseMode, ReportsTheOffendingTokenAsContext) {
  const Expected<Mode> mode = ParseMode("light, drak", {});
  ASSERT_FALSE(mode);
  EXPECT_EQ(mode.error().context, "drak");
}

}  // namespace
}  // namespace dsb
