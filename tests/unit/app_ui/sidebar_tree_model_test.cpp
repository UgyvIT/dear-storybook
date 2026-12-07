#include "panels/sidebar_tree_model.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/core/registry.h"

#include "support/fixture_storybook.h"

namespace dsb::app_ui {
namespace {

// The fixture: Display/Status badge (Default, Warning, Long text) and Layout/Card (Default).
class SidebarTreeModelTest : public ::testing::Test {
 protected:
  [[nodiscard]] SidebarTree Tree(std::string_view query = "") const {
    return BuildSidebarTree(stories_.Get(), query);
  }

  // Every story id in tree order.
  [[nodiscard]] static std::vector<std::string> Ids(const SidebarTree& tree) {
    std::vector<std::string> ids;
    for (const TreeCategory& category : tree.categories) {
      for (const TreeComponent& component : category.components) {
        for (const TreeStory& story : component.stories) {
          ids.push_back(story.story->id);
        }
      }
    }
    return ids;
  }

  dsb::testing::FixtureStorybook stories_;
};

TEST_F(SidebarTreeModelTest, GroupsEveryStoryByCategoryAndComponent) {
  const SidebarTree tree = Tree();
  ASSERT_EQ(tree.categories.size(), 2U);
  EXPECT_EQ(tree.categories[0].name, "Display");
  EXPECT_EQ(tree.categories[1].name, "Layout");
  EXPECT_EQ(tree.story_count, 4U);
  EXPECT_EQ(Ids(tree), (std::vector<std::string>{
                           "display-status-badge--default", "display-status-badge--warning",
                           "display-status-badge--long-text", "layout-card--default"}));
}

// Two headers named alike would also share one ImGui id.
TEST(SidebarTreeModel, ShowsACategoryOnceThoughAnotherSortsBetweenItsComponents) {
  const dsb::testing::FixtureStorybook fixture;
  Registry registry;
  for (const char* title : {"Forms/Button", "Forms/Inputs/Text field", "Forms/Slider"}) {
    ComponentEntry copy = *fixture.Get().Components().front();
    copy.title = title;
    ASSERT_TRUE(registry.Add(std::move(copy)));
  }
  std::vector<std::string> shown;  // "<category>: <component>" in tree order
  for (const TreeCategory& category : BuildSidebarTree(registry, "").categories) {
    for (const TreeComponent& component : category.components) {
      shown.push_back(category.name + ": " + component.component->title);
    }
  }
  EXPECT_EQ(shown, (std::vector<std::string>{"Forms: Forms/Button", "Forms: Forms/Slider",
                                             "Forms/Inputs: Forms/Inputs/Text field"}));
}

TEST_F(SidebarTreeModelTest, KeepsTheStoriesASearchMatches) {
  const SidebarTree tree = Tree("warn");
  EXPECT_EQ(Ids(tree), (std::vector<std::string>{"display-status-badge--warning"}));
  const TreeStory& story = tree.categories.at(0).components.at(0).stories.at(0);
  EXPECT_EQ(story.highlight, (std::vector<std::size_t>{0, 1, 2, 3}));
}

TEST_F(SidebarTreeModelTest, KeepsAllStoriesOfAMatchingComponent) {
  const SidebarTree tree = Tree("card");
  EXPECT_EQ(Ids(tree), (std::vector<std::string>{"layout-card--default"}));
  EXPECT_FALSE(tree.categories.at(0).components.at(0).highlight.empty());
}

TEST_F(SidebarTreeModelTest, IsEmptyWhenNothingMatches) {
  EXPECT_TRUE(Tree("zebra").Empty());
  EXPECT_TRUE(Tree("zebra").categories.empty());
}

TEST(TreeExpansion, OpensCategoriesAndClosesComponentsByDefault) {
  TreeExpansion expansion;
  EXPECT_TRUE(expansion.IsCategoryOpen("Display"));
  EXPECT_FALSE(expansion.IsComponentOpen("display-status-badge"));
  expansion.SetCategoryOpen("Display", false);
  expansion.SetComponentOpen("display-status-badge", true);
  EXPECT_FALSE(expansion.IsCategoryOpen("Display"));
  EXPECT_TRUE(expansion.IsComponentOpen("display-status-badge"));
}

TEST_F(SidebarTreeModelTest, RevealsTheSelectedStory) {
  TreeExpansion expansion;
  expansion.SetCategoryOpen("Layout", false);
  const StoryEntry* card = stories_.Get().FindStory("layout-card--default");
  ASSERT_NE(card, nullptr);
  expansion.Reveal(*card);
  EXPECT_TRUE(expansion.IsCategoryOpen("Layout"));
  EXPECT_TRUE(expansion.IsComponentOpen("layout-card"));
}

TEST_F(SidebarTreeModelTest, StepsThroughStoriesAcrossComponents) {
  const SidebarTree tree = Tree();
  EXPECT_EQ(AdjacentStory(tree, "display-status-badge--long-text", 1), "layout-card--default");
  EXPECT_EQ(AdjacentStory(tree, "layout-card--default", -1), "display-status-badge--long-text");
  EXPECT_EQ(AdjacentStory(tree, "layout-card--default", 1), "layout-card--default");
  EXPECT_EQ(AdjacentStory(tree, "", 1), "display-status-badge--default");
  EXPECT_EQ(AdjacentStory(Tree("zebra"), "", 1), "");
}

}  // namespace
}  // namespace dsb::app_ui
