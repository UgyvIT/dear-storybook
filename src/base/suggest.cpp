#include "dsb/base/suggest.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/strings.h"

namespace dsb {

std::size_t EditDistance(std::string_view a, std::string_view b) {
  // Optimal string alignment distance (Damerau-Levenshtein without repeated edits of one
  // substring): an adjacent transposition such as "stroy" -> "story" costs one edit, which
  // matches how people mistype. Three rolling rows: O(|a| * |b|) time, O(|b|) memory.
  const auto same = [&](std::size_t i, std::size_t j) {
    return LowerAscii(a[i - 1]) == LowerAscii(b[j - 1]);
  };
  std::vector<std::size_t> before_previous(b.size() + 1);
  std::vector<std::size_t> previous(b.size() + 1);
  std::vector<std::size_t> current(b.size() + 1);
  std::iota(previous.begin(), previous.end(), std::size_t{0});

  for (std::size_t i = 1; i <= a.size(); ++i) {
    current[0] = i;
    for (std::size_t j = 1; j <= b.size(); ++j) {
      current[j] =
          std::min({previous[j] + 1, current[j - 1] + 1, previous[j - 1] + (same(i, j) ? 0 : 1)});
      if (i > 1 && j > 1 && same(i, j - 1) && same(i - 1, j)) {
        current[j] = std::min(current[j], before_previous[j - 2] + 1);
      }
    }
    std::swap(before_previous, previous);
    std::swap(previous, current);
  }
  return previous[b.size()];
}

std::optional<std::string_view> SuggestClosest(std::string_view word,
                                               std::span<const std::string_view> candidates,
                                               std::optional<std::size_t> max_distance) {
  const std::size_t limit = max_distance.value_or(std::max<std::size_t>(1, word.size() / 3));
  std::optional<std::string_view> best;
  std::size_t best_distance = std::numeric_limits<std::size_t>::max();
  for (const std::string_view candidate : candidates) {
    // The distance is at least the difference in length: one too long or too short to be close
    // is not worth the comparison, which costs the product of the lengths.
    const std::size_t length_difference = word.size() > candidate.size()
                                              ? word.size() - candidate.size()
                                              : candidate.size() - word.size();
    if (length_difference > limit) {
      continue;
    }
    const std::size_t distance = EditDistance(word, candidate);
    if (distance <= limit && distance < best_distance) {
      best = candidate;
      best_distance = distance;
    }
  }
  return best;
}

std::string DidYouMean(std::string_view word, std::span<const std::string_view> candidates) {
  const std::optional<std::string_view> closest = SuggestClosest(word, candidates);
  return closest ? std::format("; did you mean '{}'?", *closest) : std::string();
}

}  // namespace dsb
