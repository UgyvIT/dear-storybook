#include "panels/sidebar_rows.h"

#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "support/fixture_storybook.h"

namespace dsb::app_ui {
namespace {

// The fixture: Display/Status badge (Default, Warning, Long text) and Layout/Card (Default).
class SidebarRowsTest : public ::testing::Test {
 protected:
  // Each row as "<indent><label>", the indent two spaces per level, with "+" before folded
  // and "-" before unfolded rows; stories of the sections as "[F] <id>" and "[R] <id>".
  [[nodiscard]] std::vector<std::string> Rows() {
    tree_ = BuildSidebarTree(stories_.Get(), state_.search);
    std::vector<std::string> lines;
    for (const SidebarRow& row : BuildSidebarRows({.tree = &tree_,
                                                   .state = &state_,
                                                   .registry = &stories_.Get(),
                                                   .expansion = &expansion_,
                                                   .sections = sections_})) {
      lines.push_back(Line(row));
    }
    return lines;
  }

  [[nodiscard]] static std::string Line(const SidebarRow& row) {
    std::string line(static_cast<std::size_t>(row.level) * 2, ' ');
    if (row.kind != RowKind::kStory) {
      line += row.open ? "- " : "+ ";
    } else if (row.section != RowSection::kTree) {
      line += row.section == RowSection::kFavourites ? "[F] " : "[R] ";
      return line + row.story->id;
    }
    line += row.label;
    return line;
  }

  dsb::testing::FixtureStorybook stories_;
  AppState state_;
  TreeExpansion expansion_;
  SectionsOpen sections_;
  SidebarTree tree_;
};

using Lines = std::vector<std::string>;

TEST_F(SidebarRowsTest, StartsWithOpenCategoriesAndClosedComponents) {
  EXPECT_EQ(Rows(), (Lines{"- Display", "  + Status badge", "- Layout", "  + Card"}));
}

TEST_F(SidebarRowsTest, ShowsTheStoriesOfOpenComponentsOnly) {
  expansion_.SetComponentOpen("display-status-badge", true);
  expansion_.SetCategoryOpen("Layout", false);
  EXPECT_EQ(Rows(), (Lines{"- Display", "  - Status badge", "    Default", "    Warning",
                           "    Long text", "+ Layout"}));
}

TEST_F(SidebarRowsTest, ShowsTheSectionsOnlyWithStoriesInThem) {
  state_.favourites = {"display-status-badge--warning"};
  EXPECT_EQ(Rows().at(0), "- Favourites");
  EXPECT_EQ(Rows().at(1), "  [F] display-status-badge--warning");
  EXPECT_EQ(Rows().at(2), "- Display");  // no Recent: nothing was opened yet

  state_.favourites.clear();
  state_.recents = {"layout-card--default", "display-status-badge--default"};
  EXPECT_EQ(Rows(),
            (Lines{"- Recent", "  [R] layout-card--default", "  [R] display-status-badge--default",
                   "- Display", "  + Status badge", "- Layout", "  + Card"}));
}

TEST_F(SidebarRowsTest, SkipsStoriesTheRegistryNoLongerHas) {
  state_.favourites = {"display-status-badge--renamed", "layout-card--default"};
  state_.recents = {"display-status-badge--renamed"};
  EXPECT_EQ(Rows(), (Lines{"- Favourites", "  [F] layout-card--default", "- Display",
                           "  + Status badge", "- Layout", "  + Card"}));
}

TEST_F(SidebarRowsTest, FoldsASectionToItsHeader) {
  state_.favourites = {"display-status-badge--warning"};
  sections_.favourites = false;
  EXPECT_EQ(Rows().at(0), "+ Favourites");
  EXPECT_EQ(Rows().at(1), "- Display");
}

TEST_F(SidebarRowsTest, UnfoldsEveryMatchAndHidesTheSectionsWhileSearching) {
  state_.favourites = {"display-status-badge--warning"};
  state_.recents = {"display-status-badge--warning"};
  expansion_.SetCategoryOpen("Display", false);
  state_.search = "warn";
  EXPECT_EQ(Rows(), (Lines{"- Display", "  - Status badge", "    Warning"}));
}

TEST_F(SidebarRowsTest, CarriesTheSearchHighlightsAndCounts) {
  state_.search = "de";
  tree_ = BuildSidebarTree(stories_.Get(), state_.search);
  const std::vector<SidebarRow> rows = BuildSidebarRows(
      {.tree = &tree_, .state = &state_, .registry = &stories_.Get(), .expansion = &expansion_});
  ASSERT_GE(rows.size(), 3U);
  EXPECT_EQ(rows[1].kind, RowKind::kComponent);
  EXPECT_EQ(rows[1].count, 3U);  // every story's path has a "d" before an "e"
  ASSERT_EQ(rows[2].label, "Default");
  EXPECT_EQ(std::vector<std::size_t>(rows[2].highlight.begin(), rows[2].highlight.end()),
            (std::vector<std::size_t>{0, 1}));
}

}  // namespace
}  // namespace dsb::app_ui
