#include "fuzzy_match.h"

#include <cstddef>
#include <optional>
#include <string_view>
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
  const std::optional<FuzzyMatch> match = MatchFuzzy("\u00FC", "M\u00FCller");
  ASSERT_TRUE(match.has_value());
  EXPECT_EQ(match.value_or(FuzzyMatch{}).positions, (std::vector<std::size_t>{1, 2}))
      << "every byte of the matched character, so a highlight never splits it";
}

// Case is ignored beyond ASCII too; accents are not: o is not \u00F6.
TEST(MatchFuzzy, IgnoresTheCaseOfLettersWithAccentsAndOtherScripts) {
  EXPECT_TRUE(MatchFuzzy("\u0151r\u00FCl", "\u0150R\u00DCLT").has_value());   // őrül, ŐRÜLT
  EXPECT_TRUE(MatchFuzzy("\u00C1RV\u00CDZ", "\u00E1rv\u00EDz").has_value());  // ÁRVÍZ, árvíz
  EXPECT_TRUE(MatchFuzzy("\u043A\u043D\u043E\u043F", "\u041A\u043D\u043E\u043F\u043A\u0430")
                  .has_value());  // кноп, Кнопка
  EXPECT_FALSE(MatchFuzzy("o", "\u00D6").has_value());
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
