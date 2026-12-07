#include "panels/sidebar.h"

#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "dsb/assets/icons_lucide.h"

#include "panels/sidebar_row_view.h"
#include "shortcuts.h"
#include "widgets/empty_state.h"
#include "widgets/scopes.h"
#include "widgets/search_box.h"

namespace dsb::app_ui {
namespace {

// The smallest story file, narrow enough for the code box of a 280 px sidebar. Components
// without stories get a "Default" story, so none is listed. Plain literals, because
// clang-format would reflow a raw string tagged as C++.
constexpr std::string_view kStorySnippet =
    "#include \"dsb/dsb.h\"\n"
    "\n"
    "dsb::Component<Props> kCard{\n"
    "    .title = \"Layout/Card\",\n"
    "    .render = DrawCard};";

void DrawNoStories(const Tokens& tokens) {
  static_cast<void>(EmptyState(
      tokens, {.icon = icons::kLibrary,
               .title = "No stories yet",
               .body = "Declare a dsb::Component in a .stories.cpp file and rebuild; its "
                       "stories appear here.",
               .code = kStorySnippet}));
}

// Returns whether "Clear search" was clicked.
bool DrawNoMatches(const Tokens& tokens, std::string_view query) {
  const std::string title = "No stories match '" + std::string(query) + "'";
  return EmptyState(tokens, {.icon = icons::kSearchX,
                             .title = title,
                             .body = "The search looks at category, component and story names.",
                             .action = "Clear search"});
}

// The first ID pushed for a row: the same story can be in the tree, Favourites and Recent,
// and a category could share its name with a component id.
int RowPlace(const SidebarRow& row) {
  constexpr int kKinds = 8;
  return (static_cast<int>(row.section) * kKinds) + static_cast<int>(row.kind);
}

// The second ID: stable while rows above appear and disappear, so the keyboard focus stays on
// its row when a section grows.
std::string_view RowKey(const SidebarRow& row) {
  if (row.story != nullptr) {
    return row.story->id;
  }
  if (row.component != nullptr) {
    return row.component->id;
  }
  return row.label;
}

}  // namespace

// What the rows asked for in one frame, applied after the rows are drawn, because both change
// the lists the sections are made from.
struct SidebarPanel::RowActions {
  std::string_view select;     ///< A story id.
  std::string_view favourite;  ///< A story id whose favourite to toggle.
};

char32_t SidebarPanel::Icon() const {
  return icons::kLibrary;
}

void SidebarPanel::Draw(AppContext& app) {
  const Tokens& tokens = *app.tokens;
  if (app.service->Stories().StoryCount() == 0) {
    DrawNoStories(tokens);
    return;
  }
  RevealSelection(app);
  const std::string keys = FormatChord(shortcut::kFocusSearch);
  static_cast<void>(SearchBox(tokens, "search", app.state->search,
                              {.hint = "Search stories", .keys = keys, .focus = focus_search_}));
  focus_search_ = false;
  if (Tree(app).Empty()) {
    if (DrawNoMatches(tokens, app.state->search)) {
      app.state->search.clear();
    }
    return;
  }
  DrawTree(app);
}

std::string_view SidebarPanel::AdjacentStory(const AppContext& app, int step) {
  return app_ui::AdjacentStory(Tree(app), app.state->selected_story_id, step);
}

const SidebarTree& SidebarPanel::Tree(const AppContext& app) {
  const Registry& registry = app.service->Stories();
  const std::string& query = app.state->search;
  if (&registry != tree_registry_ || registry.StoryCount() != tree_story_count_
      || query != tree_query_) {
    tree_ = BuildSidebarTree(registry, query);
    tree_registry_ = &registry;
    tree_story_count_ = registry.StoryCount();
    tree_query_ = query;
  }
  return tree_;
}

void SidebarPanel::RevealSelection(const AppContext& app) {
  const std::string& selected = app.state->selected_story_id;
  if (selected == revealed_story_) {
    return;
  }
  revealed_story_ = selected;
  if (const StoryEntry* story = app.service->Stories().FindStory(selected)) {
    expansion_.Reveal(*story);
    scroll_to_selection_ = true;
  }
}

void SidebarPanel::DrawTree(AppContext& app) {
  AppState& state = *app.state;
  const std::vector<SidebarRow> rows = BuildSidebarRows({.tree = &Tree(app),
                                                         .state = &state,
                                                         .registry = &app.service->Stories(),
                                                         .expansion = &expansion_,
                                                         .sections = sections_});
  RowActions actions;
  // A child window keeps the search box in place while the tree scrolls; flattened, so
  // keyboard navigation goes on from the box into the tree.
  if (ImGui::BeginChild("tree", ImVec2(0.0F, 0.0F), ImGuiChildFlags_NavFlattened)) {
    // Rows touch, and a Selectable pads its box by half the item spacing.
    const StyleScope touching(ImGuiStyleVar_ItemSpacing, ImVec2(0.0F, 0.0F));
    for (const SidebarRow& row : rows) {
      DrawRow(*app.tokens, row, state, actions);
    }
  }
  ImGui::EndChild();
  // A search that hides the selection keeps the request for when it ends.
  if (state.search.empty()) {
    scroll_to_selection_ = false;
  }
  if (!actions.favourite.empty()) {
    ToggleFavourite(state, actions.favourite);
  }
  if (!actions.select.empty()) {
    state.selected_story_id = actions.select;
    AddRecent(state, actions.select);
  }
}

void SidebarPanel::DrawRow(const Tokens& tokens, const SidebarRow& row, const AppState& state,
                           RowActions& actions) {
  const IdScope place(RowPlace(row));
  const IdScope key(RowKey(row));
  const bool selected = row.story != nullptr && row.story->id == state.selected_story_id;
  const RowLook look{
      .selected = selected,
      .favourite = row.story != nullptr && IsFavourite(state, row.story->id),
      .reveal = selected && scroll_to_selection_ && row.section == RowSection::kTree};
  const RowInput input = DrawSidebarRow(tokens, row, look);
  if (look.reveal) {
    scroll_to_selection_ = false;  // asked to show itself, which it does
  }
  if (row.kind == RowKind::kStory) {
    if (input.favourite) {
      actions.favourite = row.story->id;
    }
    if (input.pressed) {
      actions.select = row.story->id;
    }
    return;
  }
  // While searching every row is unfolded, so folding would only hide matches.
  const bool toggle = input.pressed || (input.collapse && row.open) || (input.expand && !row.open);
  if (toggle && state.search.empty()) {
    SetOpen(row, !row.open);
  }
}

void SidebarPanel::SetOpen(const SidebarRow& row, bool open) {
  switch (row.kind) {
    case RowKind::kFavourites:
      sections_.favourites = open;
      return;
    case RowKind::kRecent:
      sections_.recent = open;
      return;
    case RowKind::kCategory:
      expansion_.SetCategoryOpen(row.label, open);
      return;
    case RowKind::kComponent:
      expansion_.SetComponentOpen(row.component->id, open);
      return;
    case RowKind::kStory:
      return;
  }
}

}  // namespace dsb::app_ui
