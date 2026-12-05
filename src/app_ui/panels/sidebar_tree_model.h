#pragma once

#include <cstddef>
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/core/registry.h"

namespace dsb::app_ui {

/// A story row: the story and the characters of its name the search matched.
struct TreeStory {
  const StoryEntry* story = nullptr;
  std::vector<std::size_t> highlight;
};

/// A component row with the stories shown under it.
struct TreeComponent {
  const ComponentEntry* component = nullptr;
  std::vector<std::size_t> highlight;  ///< In the component's name.
  std::vector<TreeStory> stories;
};

/// A category section ("DISPLAY"); the name is empty for components without a category.
struct TreeCategory {
  std::string name;
  std::vector<TreeComponent> components;
};

/// The registry as the sidebar shows it, filtered by a search.
struct SidebarTree {
  std::vector<TreeCategory> categories;
  std::size_t story_count = 0;  ///< Stories shown.

  [[nodiscard]] bool Empty() const noexcept { return story_count == 0; }
};

/// The sidebar's tree for `query`: categories in the registry's (alphabetical) order, then
/// components, then stories in declaration order. A story stays when the query fuzzy-matches
/// "Category/Component/Story"; a component whose title matches keeps all its stories. An empty
/// query keeps everything.
[[nodiscard]] SidebarTree BuildSidebarTree(const Registry& registry, std::string_view query);

/// Which sections and components are open. Categories start open and components closed, so
/// the first view is a calm list of categories and components.
class TreeExpansion {
 public:
  [[nodiscard]] bool IsCategoryOpen(std::string_view category) const;
  [[nodiscard]] bool IsComponentOpen(std::string_view component_id) const;
  void SetCategoryOpen(std::string_view category, bool open);
  void SetComponentOpen(std::string_view component_id, bool open);
  /// Opens the category and component of `story`, so the selection is never hidden.
  void Reveal(const StoryEntry& story);

 private:
  std::set<std::string, std::less<>> closed_categories_;
  std::set<std::string, std::less<>> open_components_;
};

/// The story `step` places after (positive) or before (negative) `current` in tree order,
/// across components and categories, whatever is collapsed (Alt+Down, Alt+Up). Stays at the
/// ends. An unknown or empty `current` gives the first story; an empty tree gives "".
[[nodiscard]] std::string_view AdjacentStory(const SidebarTree& tree, std::string_view current,
                                             int step);

}  // namespace dsb::app_ui
