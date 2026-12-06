#include "story_facts.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace dsb::services {
namespace {

using Facts = std::vector<std::string>;

TEST(StoryFacts, HasNoneForAStoryWithEveryDefault) {
  EXPECT_TRUE(StoryFacts(StoryEntry{}).empty());
}

TEST(StoryFacts, NamesEverySettingOfItsOwnInOrder) {
  StoryEntry story;
  story.modes = {"dark,compact", "light"};
  story.budget = {.max_render_ms = 2.5, .max_vertices = 4000, .max_draw_commands = 12};
  story.snapshot = {.threshold = 0.1, .max_diff_ratio = 0.01, .max_diff_pixels = 40};
  story.play = [](Play&) {};
  story.has_custom_render = true;
  EXPECT_EQ(StoryFacts(story),
            (Facts{"test modes: `dark,compact`, `light`",
                   "budget: at most 2.5 ms render, 4000 vertices, 12 draw commands",
                   "snapshot threshold 0.1", "up to 0.01 of pixels may differ",
                   "up to 40 pixels may differ", "play script", "own render function"}));
}

TEST(StoryFacts, NamesOnlyTheBudgetLimitsThatAreSet) {
  StoryEntry story;
  story.budget.max_draw_commands = 3;
  EXPECT_EQ(StoryFacts(story), (Facts{"budget: at most 3 draw commands"}));
}

TEST(StoryFacts, ASkippedSnapshotHidesItsTolerances) {
  StoryEntry story;
  story.snapshot = {.skip = true, .threshold = 0.2, .max_diff_pixels = 5};
  EXPECT_EQ(StoryFacts(story), (Facts{"snapshot skipped"}));
  story.snapshot.skip_reason = "animated";
  EXPECT_EQ(StoryFacts(story), (Facts{"snapshot skipped: animated"}));
}

}  // namespace
}  // namespace dsb::services
