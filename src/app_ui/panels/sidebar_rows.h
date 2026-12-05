#pragma once

#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

#include "dsb/core/registry.h"

#include "app_state.h"
#include "panels/sidebar_tree_model.h"

namespace dsb::app_ui {

/// What a sidebar row stands for. Section headers, categories and components fold; stories
/// open.
enum class RowKind { kFavourites, kRecent, kCategory, kComponent, kStory };

/// Where a row sits: in the tree, or in one of the sections that repeat stories above it. A
/// story can appear in all three at once, so the place keeps their ImGui ids apart.
enum class RowSection { kTree, kFavourites, kRecent };

/// One visible row of the sidebar, in drawing order. The rows are rebuilt every frame from the
/// cached tree and the state; they point into the registry and the tree only, never into the
/// state that clicking a row changes, so the state may change while they are drawn.
struct SidebarRow {
  RowKind kind = RowKind::kStory;
  RowSection section = RowSection::kTree;
  int level = 0;                              ///< Indentation steps.
  std::string_view label;                     ///< The name shown, as registered.
  std::span<const std::size_t> highlight{};   ///< Bytes of `label` the search matched.
  const StoryEntry* story = nullptr;          ///< Set for kStory.
  const ComponentEntry* component = nullptr;  ///< Set for kComponent.
  std::size_t count = 0;                      ///< kComponent: the stories it shows.
  bool open = false;                          ///< Folding rows: whether their children follow.
};

/// Which of the two sections above the tree are unfolded; both start open.
struct SectionsOpen {
  bool favourites = true;
  bool recent = true;
};

/// Everything the rows are made from. `tree` must be the tree of `state.search`.
struct RowSources {
  const SidebarTree* tree = nullptr;
  const AppState* state = nullptr;
  const Registry* registry = nullptr;  ///< Resolves the story ids of the sections.
  const TreeExpansion* expansion = nullptr;
  SectionsOpen sections{};
};

/// The rows to draw: Favourites and Recent, then the tree's categories, components and stories
/// as the expansion folds them. The sections show only while nothing is searched and only when
/// they hold a story the registry still has; ids it lacks (a story renamed since the settings
/// were saved) are skipped. While searching every row is unfolded, so every match shows.
[[nodiscard]] std::vector<SidebarRow> BuildSidebarRows(const RowSources& sources);

}  // namespace dsb::app_ui
