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

TEST(MatchFuzzy, PrefersRunsAndWordStarts) {
  EXPECT_GT(Score("badge", "Status badge"), Score("badge", "big and dull edge"));
  EXPECT_GT(Score("sb", "Status badge"), Score("sb", "jsonb"));
  EXPECT_GT(Score("b", "StatusBadge"), Score("b", "Stabled"));
}

}  // namespace
}  // namespace dsb::app_ui
