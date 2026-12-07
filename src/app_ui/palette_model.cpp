#include "palette_model.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/assets/icons_lucide.h"

#include "shortcuts.h"

namespace dsb::app_ui {

std::vector<PaletteItem> CollectPaletteItems(std::span<const Command> commands,
                                             const Registry& stories) {
  std::vector<PaletteItem> items;
  for (const Command& command : commands) {
    // The palette's own command, run from it, would close it and open it again at once.
    if (!CommandRegistry::IsEnabled(command) || command.id == kCommandPaletteId) {
      continue;
    }
    items.push_back({.kind = PaletteKind::kCommand,
                     .target = command.id,
                     .title = command.title,
                     .detail = command.shortcut == ImGuiKey_None ? std::string()
                                                                 : FormatChord(command.shortcut),
                     .icon = command.icon});
  }
  for (const ComponentEntry* component : stories.Components()) {
    for (const StoryEntry& story : component->stories) {
      items.push_back({.kind = PaletteKind::kStory,
                       .target = story.id,
                       .title = component->name + " / " + story.name,
                       .detail = component->category,
                       .icon = icons::kBookmark});
    }
  }
  return items;
}

std::vector<PaletteRow> RankPalette(std::span<const PaletteItem> items, std::string_view query,
                                    std::size_t limit) {
  std::vector<PaletteRow> rows;
  for (std::size_t index = 0; index < items.size(); ++index) {
    if (std::optional<FuzzyMatch> match = MatchFuzzy(query, items[index].title)) {
      rows.push_back({.item = index, .match = std::move(*match)});
    }
  }
  std::ranges::stable_sort(rows, [](const PaletteRow& left, const PaletteRow& right) {
    return left.match.score > right.match.score;
  });
  if (rows.size() > limit) {
    rows.resize(limit);
  }
  return rows;
}

}  // namespace dsb::app_ui
