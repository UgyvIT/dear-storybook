#pragma once

// What the command palette lists and how a query ranks it, apart from drawing, so the
// ranking is tested without a frame.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/core/registry.h"

#include "commands.h"
#include "fuzzy_match.h"

namespace dsb::app_ui {

enum class PaletteKind : std::uint8_t { kCommand, kStory };

/// One thing the palette can run: a command, or a story to open.
struct PaletteItem {
  PaletteKind kind = PaletteKind::kCommand;
  std::string target{};  ///< The command's id, or the story's.
  std::string title{};   ///< What a query matches: "Zoom in", "Status badge / Warning".
  std::string detail{};  ///< Shown at the right: the command's shortcut, the story's category.
  char32_t icon = 0;
};

/// A row of the palette: the item it shows and where the query matched the item's title.
struct PaletteRow {
  std::size_t item = 0;
  FuzzyMatch match{};
};

/// The commands that can run now, in registration order, then every story in registry order.
/// The palette's own command is left out.
[[nodiscard]] std::vector<PaletteItem> CollectPaletteItems(std::span<const Command> commands,
                                                           const Registry& stories);

/// The first `limit` items whose title matches `query`, best first; equal scores keep the
/// items' order, so commands come before stories. An empty query lists the items in order.
[[nodiscard]] std::vector<PaletteRow> RankPalette(std::span<const PaletteItem> items,
                                                  std::string_view query, std::size_t limit);

}  // namespace dsb::app_ui
