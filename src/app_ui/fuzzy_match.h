#pragma once

#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

namespace dsb::app_ui {

/// Where a query was found in a text, for highlighting, and how well it fits.
struct FuzzyMatch {
  std::vector<std::size_t> positions;  ///< Every byte of the matched characters, ascending.
  int score = 0;                       ///< Higher is better; only comparable for one query.
};

/// Finds the characters of `query` in `text` as a subsequence, ignoring the case of the letters
/// utf8::LowerLetter folds (Latin, Greek, Cyrillic): "stbdg" finds "Status badge". Runs of
/// adjacent characters and characters that start a word ("badge" in "Status badge", "Badge" in
/// "StatusBadge") score higher, so the expected item sorts first. An empty query matches everything
/// with no positions; a miss is nullopt.
[[nodiscard]] std::optional<FuzzyMatch> MatchFuzzy(std::string_view query, std::string_view text);

}  // namespace dsb::app_ui
