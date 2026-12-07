#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace dsb {

/// Edit distance between two strings where insertions, deletions, substitutions and adjacent
/// transpositions cost one each (optimal string alignment). ASCII letters compare
/// case-insensitively.
[[nodiscard]] std::size_t EditDistance(std::string_view a, std::string_view b);

/// The candidate closest to `word`, if it is close enough to be a plausible typo: within
/// `max_distance`, or a third of the word's length when `max_distance` is not given. Used for
/// "did you mean ...?" hints on unknown story ids, prop names and mode tokens.
[[nodiscard]] std::optional<std::string_view> SuggestClosest(
    std::string_view word, std::span<const std::string_view> candidates,
    std::optional<std::size_t> max_distance = std::nullopt);

/// The hint that ends an "Unknown ..." message: "; did you mean 'X'?" naming the candidate
/// SuggestClosest picks for `word`, or empty when none is close.
[[nodiscard]] std::string DidYouMean(std::string_view word,
                                     std::span<const std::string_view> candidates);

}  // namespace dsb
