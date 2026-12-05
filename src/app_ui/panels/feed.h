#pragma once

// What the Actions and Logs panels share: both list what the live story reported, newest
// first, one row per run of identical entries.

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "theme/tokens.h"

namespace dsb::app_ui {

/// One row of a feed: a run of consecutive identical entries, shown once with a count. A story
/// that reports the same thing every frame would otherwise bury everything else under hundreds
/// of equal rows.
struct FeedRow {
  std::size_t newest = 0;  ///< The index of the run's newest entry.
  std::size_t count = 0;   ///< How many entries the run has.

  bool operator==(const FeedRow&) const = default;
};

/// The rows of `entries` (oldest first, as the session keeps them), newest first. Entries
/// that `keep` rejects are skipped, so the entries on either side of a hidden one may form one
/// run; `same` says whether two entries are repeats of each other.
template <class Entry, class Keep, class Same>
[[nodiscard]] std::vector<FeedRow> FeedRows(std::span<const Entry> entries, Keep keep, Same same) {
  std::vector<FeedRow> rows;
  for (std::size_t index = entries.size(); index > 0; --index) {
    const Entry& entry = entries[index - 1];
    if (!keep(entry)) {
      continue;
    }
    if (!rows.empty() && same(entries[rows.back().newest], entry)) {
      ++rows.back().count;
    } else {
      rows.push_back({.newest = index - 1, .count = 1});
    }
  }
  return rows;
}

/// The count badge of a run: "×12", or nothing for a single entry.
[[nodiscard]] std::string RepeatLabel(std::size_t count);

/// The first line of `text`, cut to fit `width` in the current font and ending in "…" when
/// anything was cut (a later line, or the end of a long one).
[[nodiscard]] std::string FitToWidth(std::string_view text, float width);

/// The hairline under a feed's toolbar, across the panel; call it on the line after the
/// toolbar's controls. The toolbar stays put while the list under it scrolls.
void FeedToolbarRule(const Tokens& tokens);

/// Opens the scrolling region of a feed's rows, which fills the rest of the panel; rows touch,
/// without item spacing. Always pair with EndFeedList, as with ImGui::BeginChild.
bool BeginFeedList(const char* id);
void EndFeedList();

/// Draws the hairline between two rows along `y`, from `min_x` to `max_x`.
void FeedSeparator(const Tokens& tokens, float min_x, float max_x, float y);

}  // namespace dsb::app_ui
