#include "panels/sidebar.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/core/registry.h"

#include "app_state.h"
#include "sidebar_scene.h"
#include "support/fixture_storybook.h"

namespace dsb::app_ui {
namespace {

using testing::SidebarScene;

constexpr const char* kDefault = "display-status-badge--default";
constexpr const char* kWarning = "display-status-badge--warning";
constexpr const char* kLongText = "display-status-badge--long-text";
constexpr const char* kCard = "layout-card--default";

// The fixture's rows when nothing is folded open: Display, Status badge, Layout, Card. A
// selected story unfolds its component, which puts its stories under it.
class SidebarTest : public ::testing::Test {
 protected:
  dsb::testing::FixtureStorybook stories_;
  SidebarScene scene_{stories_.Get()};
};

TEST_F(SidebarTest, ClickingAStorySelectsItAndAddsItToTheRecents) {
  scene_.state.selected_story_id = kDefault;
  scene_.input.Frames(2);
  scene_.input.Click(SidebarScene::RowCentre(3));  // Display, Status badge, Default, Warning
  EXPECT_EQ(scene_.state.selected_story_id, kWarning);
  EXPECT_EQ(scene_.state.recents, (std::vector<std::string>{kWarning}));
}

TEST_F(SidebarTest, ClickingAComponentUnfoldsIt) {
  scene_.input.Frames(2);
  scene_.input.Click(SidebarScene::RowCentre(1));  // Status badge
  scene_.input.Click(SidebarScene::RowCentre(4));  // its third story
  EXPECT_EQ(scene_.state.selected_story_id, kLongText);
}

TEST_F(SidebarTest, EnterOnAStoryRowSelectsIt) {
  scene_.input.Frames(2);
  scene_.input.Tab(2);                      // the search box, then the first row: Display
  scene_.input.Press(ImGuiKey_DownArrow);   // Status badge
  scene_.input.Press(ImGuiKey_RightArrow);  // unfolds it
  scene_.input.Press(ImGuiKey_DownArrow);   // Default
  scene_.input.Press(ImGuiKey_DownArrow);   // Warning
  scene_.input.Press(ImGuiKey_Enter);
  EXPECT_EQ(scene_.state.selected_story_id, kWarning);
  EXPECT_EQ(scene_.state.recents, (std::vector<std::string>{kWarning}));
}

TEST_F(SidebarTest, LeftFoldsAndRightUnfoldsTheFocusedRow) {
  scene_.input.Frames(2);
  scene_.input.Tab(2);
  scene_.input.Press(ImGuiKey_DownArrow);   // Status badge
  scene_.input.Press(ImGuiKey_RightArrow);  // unfolded...
  scene_.input.Press(ImGuiKey_LeftArrow);   // ...and folded again, so Down skips its stories:
  scene_.input.Press(ImGuiKey_DownArrow);   // Layout
  scene_.input.Press(ImGuiKey_DownArrow);   // Card
  scene_.input.Press(ImGuiKey_RightArrow);
  scene_.input.Press(ImGuiKey_DownArrow);  // Card's Default
  scene_.input.Press(ImGuiKey_Enter);
  EXPECT_EQ(scene_.state.selected_story_id, kCard);
}

TEST_F(SidebarTest, TheStarTogglesAFavouriteWithoutSelecting) {
  scene_.state.selected_story_id = kDefault;
  scene_.input.Frames(2);
  scene_.input.MoveMouse(SidebarScene::RowCentre(3));  // hovering shows the star
  scene_.input.Click(SidebarScene::StarOf(3));
  EXPECT_TRUE(IsFavourite(scene_.state, kWarning));
  EXPECT_EQ(scene_.state.selected_story_id, kDefault);
  // Favourites now leads the sidebar: its header, then the story with its star.
  scene_.input.Click(SidebarScene::StarOf(1));
  EXPECT_FALSE(IsFavourite(scene_.state, kWarning));
}

// Each click folds a header, so the rows below it move up; the last two clicks land on Card
// and its story only if every fold took.
TEST_F(SidebarTest, ClickingASectionOrACategoryHeaderFoldsIt) {
  scene_.state.selected_story_id = kDefault;
  scene_.input.Frames(2);
  scene_.input.Click(SidebarScene::RowCentre(3));  // Warning: Recent and Warning go on top
  scene_.input.MoveMouse(SidebarScene::RowCentre(5));
  scene_.input.Click(SidebarScene::StarOf(5));  // Warning in the tree: Favourites leads now
  ASSERT_TRUE(IsFavourite(scene_.state, kWarning));
  scene_.input.Click(SidebarScene::RowCentre(0));  // Favourites folds to its header
  scene_.input.Click(SidebarScene::RowCentre(1));  // Recent too
  scene_.input.Click(SidebarScene::RowCentre(2));  // and the Display category
  scene_.input.Click(SidebarScene::RowCentre(4));  // Favourites, Recent, Display, Layout, Card
  scene_.input.Click(SidebarScene::RowCentre(5));  // Card's Default
  EXPECT_EQ(scene_.state.selected_story_id, kCard);
}

TEST_F(SidebarTest, TheRecentSectionAppearsAboveTheTreeAfterTheFirstSelection) {
  scene_.state.selected_story_id = kDefault;
  scene_.input.Frames(2);
  scene_.input.Click(SidebarScene::RowCentre(3));  // Warning
  // Recent and its one story push the tree two rows down: Long text was row 4.
  scene_.input.Click(SidebarScene::RowCentre(6));
  EXPECT_EQ(scene_.state.selected_story_id, kLongText);
}

TEST_F(SidebarTest, RevealsASelectionMadeElsewhere) {
  scene_.input.Frames(2);
  scene_.state.selected_story_id = kCard;  // say, from a deep link
  scene_.input.Frames(2);
  scene_.input.Click(SidebarScene::RowCentre(4));  // Display, Status badge, Layout, Card, Default
  EXPECT_EQ(scene_.state.recents, (std::vector<std::string>{kCard}));
}

TEST_F(SidebarTest, RequestSearchFocusPutsTheKeyboardInTheSearchBox) {
  scene_.input.Frames(2);
  EXPECT_FALSE(scene_.input.IsEditingText());
  scene_.panel.RequestSearchFocus();
  scene_.input.Frames(3);  // the focus lands a frame later, the text input a frame after that
  EXPECT_TRUE(scene_.input.IsEditingText());
  scene_.input.Type("card");
  EXPECT_EQ(scene_.state.search, "card");
}

TEST_F(SidebarTest, TypingFiltersTheTree) {
  scene_.input.Frames(2);
  scene_.panel.RequestSearchFocus();
  scene_.input.Frames(3);
  scene_.input.Type("warn");
  // Everything unfolds while searching: Display, Status badge, Warning.
  scene_.input.Click(SidebarScene::RowCentre(2));
  EXPECT_EQ(scene_.state.selected_story_id, kWarning);
  EXPECT_EQ(scene_.panel.AdjacentStory(scene_.app, 1), kWarning);  // the only story left
}

TEST_F(SidebarTest, DownGoesFromTheSearchBoxToTheMatches) {
  scene_.input.Frames(2);
  scene_.panel.RequestSearchFocus();
  scene_.input.Frames(3);
  scene_.input.Type("warn");
  scene_.input.Press(ImGuiKey_DownArrow);  // Display
  scene_.input.Press(ImGuiKey_DownArrow);  // Status badge
  scene_.input.Press(ImGuiKey_DownArrow);  // Warning
  scene_.input.Press(ImGuiKey_Enter);
  EXPECT_EQ(scene_.state.selected_story_id, kWarning);
}

TEST_F(SidebarTest, ASearchWithoutMatchesOffersToClearIt) {
  scene_.input.Frames(2);
  scene_.panel.RequestSearchFocus();
  scene_.input.Frames(3);
  scene_.input.Type("zebra");
  scene_.input.Tab(2);  // past the search box's clear button to the "Clear search" link
  scene_.input.Press(ImGuiKey_Enter);
  EXPECT_EQ(scene_.state.search, "");
}

// Both while typing, when the field holds its own copy of the text.
TEST_F(SidebarTest, TheClearButtonAndEscapeEmptyTheSearch) {
  constexpr float kSide = type_size::kBody + (2.0F * metrics::kFramePadding.y);  // the field's
  const ImVec2 clear(
      static_cast<float>(SidebarScene::kWidth) - metrics::kWindowPadding - (kSide * 0.5F),
      metrics::kWindowPadding + (kSide * 0.5F));
  scene_.input.Frames(2);
  scene_.panel.RequestSearchFocus();
  scene_.input.Frames(3);
  scene_.input.Type("warn");
  scene_.input.Click(clear);
  scene_.input.Frames(2);
  EXPECT_EQ(scene_.state.search, "");
  scene_.panel.RequestSearchFocus();
  scene_.input.Frames(3);
  scene_.input.Type("card");
  scene_.input.Press(ImGuiKey_Enter);  // the field lets go and keeps the text...
  scene_.panel.RequestSearchFocus();
  scene_.input.Frames(3);
  scene_.input.Press(ImGuiKey_Escape);  // ...which Escape takes away, rather than restoring it
  scene_.input.Frames(2);
  EXPECT_EQ(scene_.state.search, "");
}

TEST_F(SidebarTest, AdjacentStoryStepsThroughTheStoriesTheSearchLeaves) {
  scene_.state.selected_story_id = kDefault;
  EXPECT_EQ(scene_.panel.AdjacentStory(scene_.app, 1), kWarning);
  EXPECT_EQ(scene_.panel.AdjacentStory(scene_.app, 3), kCard);      // across components, folded
  EXPECT_EQ(scene_.panel.AdjacentStory(scene_.app, -1), kDefault);  // stays at the first
  scene_.state.search = "card";
  EXPECT_EQ(scene_.panel.AdjacentStory(scene_.app, 1), kCard);  // the selection is filtered out
  scene_.state.search = "zebra";
  EXPECT_EQ(scene_.panel.AdjacentStory(scene_.app, 1), "");
}

TEST(Sidebar, ScrollsARevealedSelectionIntoView) {
  const dsb::testing::FixtureStorybook stories;
  constexpr int kHeight = 140;  // room for three rows: Card's Default, the fifth, is out of sight
  SidebarScene scene(stories.Get(), ChromeTheme::kDark, kHeight);
  scene.input.Frames(2);
  scene.state.selected_story_id = kCard;
  scene.input.Frames(2);
  // Scrolled as far as it goes, the selection is the last row in sight.
  const float bottom = static_cast<float>(kHeight) - metrics::kWindowPadding;
  scene.input.Click(
      ImVec2(SidebarScene::RowCentre(0).x, bottom - (metrics::kTreeRowHeight * 0.5F)));
  EXPECT_EQ(scene.state.recents, (std::vector<std::string>{kCard}));
}

// Picked elsewhere while a search hides its row, the selection is shown once the search ends:
// the request to show it used to be dropped with the search's rows.
TEST(Sidebar, ScrollsASelectionTheSearchHidIntoViewWhenTheSearchEnds) {
  const dsb::testing::FixtureStorybook stories;
  constexpr int kHeight = 140;  // as above: Card's Default is out of sight
  SidebarScene scene(stories.Get(), ChromeTheme::kDark, kHeight);
  scene.state.search = "badge";
  scene.input.Frames(2);
  scene.state.selected_story_id = kCard;  // from the command palette, say
  scene.input.Frames(2);
  scene.state.search.clear();
  scene.input.Frames(2);
  const float bottom = static_cast<float>(kHeight) - metrics::kWindowPadding;
  scene.input.Click(
      ImVec2(SidebarScene::RowCentre(0).x, bottom - (metrics::kTreeRowHeight * 0.5F)));
  EXPECT_EQ(scene.state.recents, (std::vector<std::string>{kCard}));
}

TEST(Sidebar, ShowsNoSearchBoxWithoutStories) {
  const Registry empty{};
  SidebarScene scene(empty);
  scene.input.Frames(2);
  scene.panel.RequestSearchFocus();
  scene.input.Frames(3);
  EXPECT_FALSE(scene.input.IsEditingText());
}

TEST(Sidebar, IsTheStoriesPanel) {
  const SidebarPanel panel;
  EXPECT_EQ(panel.Id(), "sidebar");
  EXPECT_EQ(panel.Title(), "Stories");
}

}  // namespace
}  // namespace dsb::app_ui
