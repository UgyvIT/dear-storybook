#include "panels/sidebar_rows.h"

#include <string>
#include <string_view>
#include <vector>

namespace dsb::app_ui {
namespace {

// The stories of `ids` that `registry` has, in order.
std::vector<const StoryEntry*> KnownStories(const Registry& registry,
                                            const std::vector<std::string>& ids) {
  std::vector<const StoryEntry*> stories;
  for (const std::string& id : ids) {
    if (const StoryEntry* story = registry.FindStory(id)) {
      stories.push_back(story);
    }
  }
  return stories;
}

struct Section {
  RowKind kind;
  RowSection place;
  std::string_view label;
  bool open;
};

void AddSection(std::vector<SidebarRow>& rows, const Section& section,
                const std::vector<const StoryEntry*>& stories) {
  if (stories.empty()) {
    return;
  }
  rows.push_back({.kind = section.kind,
                  .section = section.place,
                  .level = 0,
                  .label = section.label,
                  .open = section.open});
  if (!section.open) {
    return;
  }
  for (const StoryEntry* story : stories) {
    rows.push_back({.kind = RowKind::kStory,
                    .section = section.place,
                    .level = 1,
                    .label = story->name,
                    .story = story});
  }
}

void AddComponent(std::vector<SidebarRow>& rows, const TreeComponent& component, int level,
                  bool open) {
  rows.push_back({.kind = RowKind::kComponent,
                  .level = level,
                  .label = component.component->name,
                  .highlight = component.highlight,
                  .component = component.component,
                  .count = component.stories.size(),
                  .open = open});
  if (!open) {
    return;
  }
  for (const TreeStory& story : component.stories) {
    rows.push_back({.kind = RowKind::kStory,
                    .level = level + 1,
                    .label = story.story->name,
                    .highlight = story.highlight,
                    .story = story.story});
  }
}

void AddTree(std::vector<SidebarRow>& rows, const SidebarTree& tree, const TreeExpansion& expansion,
             bool searching) {
  for (const TreeCategory& category : tree.categories) {
    // Components without a category sit at the top level, under no header.
    int level = 0;
    bool open = true;
    if (!category.name.empty()) {
      open = searching || expansion.IsCategoryOpen(category.name);
      rows.push_back(
          {.kind = RowKind::kCategory, .level = 0, .label = category.name, .open = open});
      level = 1;
    }
    if (!open) {
      continue;
    }
    for (const TreeComponent& component : category.components) {
      AddComponent(rows, component, level,
                   searching || expansion.IsComponentOpen(component.component->id));
    }
  }
}

}  // namespace

std::vector<SidebarRow> BuildSidebarRows(const RowSources& sources) {
  const AppState& state = *sources.state;
  const bool searching = !state.search.empty();
  std::vector<SidebarRow> rows;
  if (!searching) {
    AddSection(rows,
               {.kind = RowKind::kFavourites,
                .place = RowSection::kFavourites,
                .label = "Favourites",
                .open = sources.sections.favourites},
               KnownStories(*sources.registry, state.favourites));
    AddSection(rows,
               {.kind = RowKind::kRecent,
                .place = RowSection::kRecent,
                .label = "Recent",
                .open = sources.sections.recent},
               KnownStories(*sources.registry, state.recents));
  }
  AddTree(rows, *sources.tree, *sources.expansion, searching);
  return rows;
}

}  // namespace dsb::app_ui
