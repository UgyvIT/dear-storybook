#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/core/mode_parser.h"

namespace dsb {
namespace {

Mode Make(std::string_view text, const ModeSpace& space = {}) {
  Expected<Mode> mode = ParseMode(text, space);
  EXPECT_TRUE(mode) << text << ": " << (mode ? "" : mode.error().ToString());
  return mode ? *mode : Mode{};
}

TEST(FormatMode, AlwaysNamesThemeDensityAndScale) {
  EXPECT_EQ(FormatMode(Mode{}, {}), "dark,normal,100");
}

TEST(FormatMode, AddsAxesThatDifferFromTheDefaults) {
  ModeSpace space;
  space.accents = {"default", "violet"};
  space.locales = {"en", "hu"};
  EXPECT_EQ(FormatMode(Make("light,violet,hu,phone,reduced-motion,125", space), space),
            "light,normal,125,violet,hu,phone,reduced-motion");
  EXPECT_EQ(FormatMode(Make("300x200"), {}), "dark,normal,100,300x200");
}

TEST(FormatMode, UsesExplicitAxesForAmbiguousNames) {
  ModeSpace space;
  space.accents = {"default", "light"};
  Mode mode;
  mode.accent = "light";
  EXPECT_EQ(FormatMode(mode, space), "dark,normal,100,accent=light");
  space.accents = {"default", "800x600"};
  EXPECT_EQ(FormatMode(Make("800x600"), space), "dark,normal,100,viewport=800x600");
}

TEST(FormatMode, RoundTripsThroughParseMode) {
  ModeSpace space;
  space.accents = {"default", "violet", "light"};
  space.locales = {"en", "hu"};
  // "light" is both a theme and an accent in this space, so it must be written explicitly.
  for (const char* text : {"theme=light,compact,150", "spacious,200,tablet,reduced-motion",
                           "accent=light,hu,1024x700", "theme=light,accent=violet,auto"}) {
    const Mode mode = Make(text, space);
    EXPECT_EQ(Make(FormatMode(mode, space), space), mode) << text;
  }
}

// A preset's bare name can read back as another value: a scale, or a name of another axis.
TEST(FormatMode, WritesAViewportPresetWithItsAxisWhenItsNameReadsAsAnotherValue) {
  ModeSpace space;
  space.viewports.push_back({.width = 1280, .height = 720, .preset = "720"});
  space.viewports.push_back({.width = 600, .height = 800, .preset = "compact"});
  EXPECT_EQ(FormatMode(Make("viewport=720", space), space), "dark,normal,100,viewport=720");
  EXPECT_EQ(FormatMode(Make("density=compact,viewport=compact", space), space),
            "dark,density=compact,100,viewport=compact");
  for (const char* text : {"viewport=720", "density=compact,viewport=compact,125"}) {
    const Mode mode = Make(text, space);
    EXPECT_EQ(Make(FormatMode(mode, space), space), mode) << text;
  }
}

// A mode made in code can name a preset the space sizes otherwise, or lacks: its size is what
// it renders at.
TEST(FormatMode, WritesTheSizeOfAViewportTheSpaceHasNoSuchPresetFor) {
  Mode mode;
  mode.viewport = {.width = 391, .height = 845, .preset = "phone"};
  EXPECT_EQ(FormatMode(mode, {}), "dark,normal,100,391x845");
  mode.viewport.preset = "watch";
  EXPECT_EQ(FormatMode(mode, {}), "dark,normal,100,391x845");
}

TEST(FormatMode, LeavesOutWhatTheHostsDefaultModeHas) {
  ModeSpace space;
  space.themes = {"day", "night"};
  space.accents = {"brand"};
  space.locales = {"hu"};
  const Mode mode = Make("night,compact", space);
  EXPECT_EQ(FormatMode(mode, space), "night,compact,100");
  EXPECT_EQ(Make(FormatMode(mode, space), space), mode);
}

TEST(ModeId, MatchesTheDocumentedExamples) {
  EXPECT_EQ(ModeId(Mode{}), "dark-normal-100");
  EXPECT_EQ(ModeId(Make("light,compact,150")), "light-compact-150");
  EXPECT_EQ(ModeId(Make("phone")), "dark-normal-100-v.phone");
}

TEST(ModeId, AppendsOnlyAxesThatDifferFromTheDefaults) {
  ModeSpace space;
  space.accents = {"default", "violet"};
  space.locales = {"en", "hu"};
  EXPECT_EQ(ModeId(Make("violet,hu,300x200,reduced-motion", space)),
            "dark-normal-100-a.violet-l.hu-v.300x200-rm");
}

TEST(ModeId, IsFileNameSafeForAnyHostName) {
  Mode mode;
  mode.theme = "High Contrast";
  mode.density = "Kompakt/Sűrű";
  EXPECT_EQ(ModeId(mode), "high-contrast-kompakt-suru-100");
}

}  // namespace
}  // namespace dsb
