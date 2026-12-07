#include "palette_model.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/assets/icons_lucide.h"

#include "shortcuts.h"
#include "support/fixture_storybook.h"

namespace dsb::app_ui {
namespace {

// Two commands, one of them disabled, beside the fixture's four stories: Display/Status
// badge (Default, Warning, Long text) and Layout/Card (Default).
class PaletteModelTest : public ::testing::Test {
 protected:
  PaletteModelTest() {
    commands_.Add({.id = "canvas.toggle-grid",
                   .title = "Toggle grid",
                   .icon = icons::kGrid3X3,
                   .shortcut = shortcut::kToggleGrid,
                   .run = [] {}});
    commands_.Add({.id = "story.restart",
                   .title = "Restart story",
                   .enabled = [this] { return restart_enabled_; },
                   .run = [] {}});
  }

  [[nodiscard]] std::vector<PaletteItem> Items() const {
    return CollectPaletteItems(commands_.All(), stories_.Get());
  }

  // The titles of the rows `query` ranks, best first.
  [[nodiscard]] std::vector<std::string> Titles(std::string_view query,
                                                std::size_t limit = 50) const {
    const std::vector<PaletteItem> items = Items();
    std::vector<std::string> titles;
    for (const PaletteRow& row : RankPalette(items, query, limit)) {
      titles.push_back(items.at(row.item).title);
    }
    return titles;
  }

  CommandRegistry commands_;
  bool restart_enabled_ = true;
  dsb::testing::FixtureStorybook stories_;
};

TEST_F(PaletteModelTest, ListsCommandsThenStories) {
  const std::vector<PaletteItem> items = Items();
  ASSERT_EQ(items.size(), 6U);
  EXPECT_EQ(items[0].kind, PaletteKind::kCommand);
  EXPECT_EQ(items[0].target, "canvas.toggle-grid");
  EXPECT_EQ(items[0].detail, "G");
  EXPECT_EQ(items[1].detail, "");  // no shortcut
  EXPECT_EQ(items[2].kind, PaletteKind::kStory);
  EXPECT_EQ(items[2].target, "display-status-badge--default");
  EXPECT_EQ(items[2].title, "Status badge / Default");
  EXPECT_EQ(items[2].detail, "Display");
  EXPECT_EQ(items[5].title, "Card / Default");
}

// Chosen in the palette, it closed the palette and opened it again, empty.
TEST_F(PaletteModelTest, LeavesOutThePalettesOwnCommand) {
  commands_.Add({.id = std::string(kCommandPaletteId), .title = "Command palette", .run = [] {}});
  for (const PaletteItem& item : Items()) {
    EXPECT_NE(item.target, kCommandPaletteId);
  }
  EXPECT_EQ(Items().size(), 6U);
}

TEST_F(PaletteModelTest, LeavesOutCommandsThatCannotRun) {
  restart_enabled_ = false;
  const std::vector<PaletteItem> items = Items();
  ASSERT_EQ(items.size(), 5U);
  EXPECT_EQ(items[1].kind, PaletteKind::kStory);
}

TEST_F(PaletteModelTest, AnEmptyQueryListsEverythingInOrder) {
  const std::vector<std::string> titles = Titles("");
  ASSERT_EQ(titles.size(), 6U);
  EXPECT_EQ(titles.front(), "Toggle grid");
}

TEST_F(PaletteModelTest, RanksTheClosestMatchFirst) {
  const std::vector<std::string> titles = Titles("warn");
  ASSERT_FALSE(titles.empty());
  EXPECT_EQ(titles.front(), "Status badge / Warning");
}

TEST_F(PaletteModelTest, MatchesCommandsAndStoriesAlike) {
  EXPECT_EQ(Titles("restart"), std::vector<std::string>{"Restart story"});
  EXPECT_EQ(Titles("card"), std::vector<std::string>{"Card / Default"});
  EXPECT_TRUE(Titles("zzz").empty());
}

TEST_F(PaletteModelTest, StopsAtTheLimit) {
  EXPECT_EQ(Titles("", 3).size(), 3U);
}

}  // namespace
}  // namespace dsb::app_ui
