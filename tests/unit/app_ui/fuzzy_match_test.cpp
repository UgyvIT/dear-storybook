#include "fuzzy_match.h"

#include <optional>
#include <vector>

#include <gtest/gtest.h>

namespace dsb::app_ui {
namespace {

int Score(std::string_view query, std::string_view text) {
  const std::optional<FuzzyMatch> match = MatchFuzzy(query, text);
  return match ? match->score : -1;
}

TEST(MatchFuzzy, FindsASubsequenceIgnoringCase) {
  const std::optional<FuzzyMatch> match = MatchFuzzy("stbdg", "Status badge");
  ASSERT_TRUE(match.has_value());
  EXPECT_EQ(match.value_or(FuzzyMatch{}).positions, (std::vector<std::size_t>{0, 1, 7, 9, 10}));
}

TEST(MatchFuzzy, MissesWhenACharacterIsAbsentOrOutOfOrder) {
  EXPECT_FALSE(MatchFuzzy("zebra", "Status badge").has_value());
  EXPECT_FALSE(MatchFuzzy("egdab", "badge").has_value());
}

TEST(MatchFuzzy, MatchesEverythingWithAnEmptyQuery) {
  const std::optional<FuzzyMatch> match = MatchFuzzy("", "Status badge");
  ASSERT_TRUE(match.has_value());
  EXPECT_TRUE(match.value_or(FuzzyMatch{.positions = {1}}).positions.empty());
}

// "\u00E9" (é) is C3 A9 in UTF-8: the bytes of "\u00C1" (Á, C3 81) and "\u00A9" (©, C2 A9) hold
// it as a subsequence, the text does not.
TEST(MatchFuzzy, MatchesCharactersNotTheBytesOfThem) {
  EXPECT_FALSE(MatchFuzzy("\u00E9", "\u00C1r \u00A9").has_value());
  const std::optional<FuzzyMatch> match = MatchFuzzy("\u00FC", "\u00DCnnep \u00FC");
  ASSERT_TRUE(match.has_value());
  EXPECT_EQ(match.value_or(FuzzyMatch{}).positions, (std::vector<std::size_t>{7, 8}))
      << "every byte of the matched character, so a highlight never splits it";
}

TEST(MatchFuzzy, ScoresARunOfWiderCharactersAsARun) {
  EXPECT_EQ(Score("\u00E1\u00E9", "x\u00E1\u00E9"), Score("ae", "xae"));
}

TEST(MatchFuzzy, PrefersRunsAndWordStarts) {
  EXPECT_GT(Score("badge", "Status badge"), Score("badge", "big and dull edge"));
  EXPECT_GT(Score("sb", "Status badge"), Score("sb", "jsonb"));
  EXPECT_GT(Score("b", "StatusBadge"), Score("b", "Stabled"));
}

}  // namespace
}  // namespace dsb::app_ui
