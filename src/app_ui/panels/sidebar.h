#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "dsb/core/registry.h"

#include "app_context.h"
#include "panel.h"
#include "panels/sidebar_rows.h"
#include "panels/sidebar_tree_model.h"

namespace dsb::app_ui {

/// The Sidebar panel (section 5.3 of the design): a search box, the Favourites and Recent
/// sections, and the tree of categories, components and stories. Clicking a story, or Enter on
/// it, selects it in the AppState and adds it to the recents; the workbench opens the selected
/// story after the frame, so the sidebar never talks to the canvas.
class SidebarPanel final : public Panel {
 public:
  [[nodiscard]] std::string_view Id() const override { return "sidebar"; }
  [[nodiscard]] std::string_view Title() const override { return "Stories"; }
  [[nodiscard]] char32_t Icon() const override;
  void Draw(AppContext& app) override;

  /// Gives the search box the keyboard on the next Draw. The workbench's focus-search commands
  /// ("/" and Ctrl+F) call it, because only the panel draws the box.
  void RequestSearchFocus() noexcept { focus_search_ = true; }

  /// The story `step` places after (positive) or before (negative) the selected one among the
  /// stories the current search leaves, whatever is folded (Alt+Down, Alt+Up). Stays at the
  /// ends; with no selection, the first story; "" when the search leaves none. The view stays
  /// valid as long as the registry. The workbench selects the story, and the next Draw unfolds
  /// the tree to show it.
  [[nodiscard]] std::string_view AdjacentStory(const AppContext& app, int step);

 private:
  struct RowActions;

  /// The tree for the current search, rebuilt only when the search (or the registry) changed:
  /// fuzzy matching every story each frame would grow with the storybook.
  const SidebarTree& Tree(const AppContext& app);
  /// Unfolds the tree to a selection made anywhere (deep link, Alt+Down, the palette) once.
  void RevealSelection(const AppContext& app);
  void DrawTree(AppContext& app);
  void DrawRow(const Tokens& tokens, const SidebarRow& row, const AppState& state,
               RowActions& actions);
  void SetOpen(const SidebarRow& row, bool open);

  SidebarTree tree_;
  std::string tree_query_;
  const Registry* tree_registry_ = nullptr;  ///< Null until the first build.
  std::size_t tree_story_count_ = 0;
  TreeExpansion expansion_;
  SectionsOpen sections_;
  std::string revealed_story_;  ///< The selection RevealSelection last acted on.
  bool scroll_to_selection_ = false;
  bool focus_search_ = false;
};

}  // namespace dsb::app_ui
