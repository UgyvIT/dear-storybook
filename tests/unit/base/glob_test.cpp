#include "dsb/base/glob.h"

#include <gtest/gtest.h>

namespace dsb {
namespace {

TEST(GlobMatch, LiteralPatternMatchesWholeString) {
  EXPECT_TRUE(GlobMatch("display-badge--default", "display-badge--default"));
  EXPECT_FALSE(GlobMatch("display-badge", "display-badge--default"));
}

TEST(GlobMatch, StarMatchesAnyRunIncludingSlashes) {
  EXPECT_TRUE(GlobMatch("Display/*", "Display/Status badge"));
  EXPECT_TRUE(GlobMatch("*", ""));
  EXPECT_TRUE(GlobMatch("*badge*", "display-status-badge--default"));
  EXPECT_TRUE(GlobMatch("a*b*c", "a/x/b/y/c"));
  EXPECT_FALSE(GlobMatch("a*b*c", "a/x/b/y"));
}

TEST(GlobMatch, StarStaysAWildcardOverAStarInTheText) {
  EXPECT_TRUE(GlobMatch("a*", "a*b"));
  EXPECT_TRUE(GlobMatch("Rating/*", "Rating/*****"));
  EXPECT_TRUE(GlobMatch("*b", "*b"));
  EXPECT_FALSE(GlobMatch("a*c", "a*b"));
}

TEST(GlobMatch, QuestionMarkMatchesExactlyOneCodePoint) {
  EXPECT_TRUE(GlobMatch("Kijelz?k/*", "Kijelzők/Állapotcímke"));
  EXPECT_FALSE(GlobMatch("a?c", "ac"));
  EXPECT_FALSE(GlobMatch("a?c", "abbc"));
}

TEST(GlobMatch, IgnoresAsciiCase) {
  EXPECT_TRUE(GlobMatch("display/*", "Display/Status badge"));
  EXPECT_TRUE(GlobMatch("DISPLAY-*", "display-badge"));
}

TEST(GlobMatch, BacktracksAcrossRepeatedPrefixes) {
  EXPECT_TRUE(GlobMatch("*ab", "aaab"));
  EXPECT_TRUE(GlobMatch("*a*a*a*b", "aaaaaaaaab"));
  EXPECT_FALSE(GlobMatch("*a*a*a*b", "aaaaaaaaaa"));
}

TEST(GlobMatchAny, MatchesAnyCommaSeparatedPattern) {
  EXPECT_TRUE(GlobMatchAny("Inputs/*, Display/*", "Display/Avatar"));
  EXPECT_FALSE(GlobMatchAny("Inputs/*,Feedback/*", "Display/Avatar"));
}

TEST(GlobMatchAny, EmptyPatternListMatchesEverything) {
  EXPECT_TRUE(GlobMatchAny("", "anything"));
  EXPECT_TRUE(GlobMatchAny("  ", "anything"));
}

}  // namespace
}  // namespace dsb
