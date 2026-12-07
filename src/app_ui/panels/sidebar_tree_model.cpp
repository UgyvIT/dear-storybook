#include "panels/sidebar_tree_model.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "fuzzy_match.h"

namespace dsb::app_ui {
namespace {

std::vector<std::size_t> Highlight(std::string_view query, std::string_view text) {
  if (query.empty()) {
    return {};
  }
  std::optional<FuzzyMatch> match = MatchFuzzy(query, text);
  return match ? std::move(match->positions) : std::vector<std::size_t>{};
}

// The component's row with the stories `query` keeps; no stories when none fits.
TreeComponent Filter(const ComponentEntry& component, std::string_view query) {
  TreeComponent row{
      .component = &component, .highlight = Highlight(query, component.name), .stories = {}};
  const bool title_matches = MatchFuzzy(query, component.title).has_value();
  for (const StoryEntry& story : component.stories) {
    if (title_matches || MatchFuzzy(query, story.Path()).has_value()) {
      row.stories.push_back({.story = &story, .highlight = Highlight(query, story.name)});
    }
  }
  return row;
}

std::vector<const StoryEntry*> Flatten(const SidebarTree& tree) {
  std::vector<const StoryEntry*> stories;
  for (const TreeCategory& category : tree.categories) {
    for (const TreeComponent& component : category.components) {
      for (const TreeStory& story : component.stories) {
        stories.push_back(story.story);
      }
    }
  }
  return stories;
}

}  // namespace

SidebarTree BuildSidebarTree(const Registry& registry, std::string_view query) {
  SidebarTree tree;
  for (const ComponentEntry* component : registry.Components()) {
    TreeComponent row = Filter(*component, query);
    if (row.stories.empty()) {
      continue;
    }
    // Components come in id order, which can put another category between two components of
    // one ("Forms/Inputs/Text field" between "Forms/Button" and "Forms/Slider"): a category
    // shows once, where its first component is.
    auto category = std::ranges::find(tree.categories, component->category, &TreeCategory::name);
    if (category == tree.categories.end()) {
      tree.categories.push_back({.name = component->category, .components = {}});
      category = std::prev(tree.categories.end());
    }
    tree.story_count += row.stories.size();
    category->components.push_back(std::move(row));
  }
  return tree;
}

bool TreeExpansion::IsCategoryOpen(std::string_view category) const {
  return !closed_categories_.contains(category);
}

bool TreeExpansion::IsComponentOpen(std::string_view component_id) const {
  return open_components_.contains(component_id);
}

void TreeExpansion::SetCategoryOpen(std::string_view category, bool open) {
  if (open) {
    closed_categories_.erase(std::string(category));
  } else {
    closed_categories_.emplace(category);
  }
}

void TreeExpansion::SetComponentOpen(std::string_view component_id, bool open) {
  if (open) {
    open_components_.emplace(component_id);
  } else {
    open_components_.erase(std::string(component_id));
  }
}

void TreeExpansion::Reveal(const StoryEntry& story) {
  if (story.component == nullptr) {
    return;
  }
  SetCategoryOpen(story.component->category, true);
  SetComponentOpen(story.component->id, true);
}

std::string_view AdjacentStory(const SidebarTree& tree, std::string_view current, int step) {
  const std::vector<const StoryEntry*> stories = Flatten(tree);
  if (stories.empty()) {
    return {};
  }
  const auto found = std::ranges::find_if(
      stories, [current](const StoryEntry* story) { return story->id == current; });
  if (found == stories.end()) {
    return stories.front()->id;
  }
  const auto last = static_cast<std::ptrdiff_t>(stories.size()) - 1;
  const std::ptrdiff_t index =
      std::clamp<std::ptrdiff_t>((found - stories.begin()) + step, 0, last);
  return stories[static_cast<std::size_t>(index)]->id;
}

}  // namespace dsb::app_ui
