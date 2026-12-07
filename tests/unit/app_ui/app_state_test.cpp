#include "app_state.h"

#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "support/fixture_storybook.h"

namespace dsb::app_ui {
namespace {

using Ids = std::vector<std::string>;

TEST(AddRecent, PutsTheNewestFirstWithoutDuplicates) {
  AppState state;
  AddRecent(state, "a");
  AddRecent(state, "b");
  AddRecent(state, "c");
  AddRecent(state, "a");
  EXPECT_EQ(state.recents, (Ids{"a", "c", "b"}));
}

TEST(AddRecent, ForgetsTheOldestBeyondTheLimit) {
  AppState state;
  for (std::size_t i = 0; i < kMaxRecents + 2; ++i) {
    AddRecent(state, "story-" + std::to_string(i));
  }
  ASSERT_EQ(state.recents.size(), kMaxRecents);
  EXPECT_EQ(state.recents.front(), "story-" + std::to_string(kMaxRecents + 1));
  EXPECT_EQ(state.recents.back(), "story-2");
}

TEST(AddRecent, IgnoresAnEmptyId) {
  AppState state;
  AddRecent(state, "");
  EXPECT_TRUE(state.recents.empty());
}

TEST(ToggleFavourite, AddsInOrderAndRemovesAgain) {
  AppState state;
  EXPECT_TRUE(ToggleFavourite(state, "b"));
  EXPECT_TRUE(ToggleFavourite(state, "a"));
  EXPECT_EQ(state.favourites, (Ids{"b", "a"}));
  EXPECT_TRUE(IsFavourite(state, "a"));

  EXPECT_FALSE(ToggleFavourite(state, "b"));
  EXPECT_EQ(state.favourites, (Ids{"a"}));
  EXPECT_FALSE(IsFavourite(state, "b"));
}

TEST(ToggleFavourite, IgnoresAnEmptyId) {
  AppState state;
  EXPECT_FALSE(ToggleFavourite(state, ""));
  EXPECT_TRUE(state.favourites.empty());
}

TEST(ForgetMissingStories, KeepsOnlyStoriesTheRegistryHas) {
  const testing::FixtureStorybook storybook;
  AppState state;
  state.favourites = {"display-status-badge--warning", "gone--story", "layout-card--default"};
  state.recents = {"renamed--story", "display-status-badge--default"};
  state.selected_story_id = "gone--story";

  ForgetMissingStories(state, storybook.Get());

  EXPECT_EQ(state.favourites, (Ids{"display-status-badge--warning", "layout-card--default"}));
  EXPECT_EQ(state.recents, (Ids{"display-status-badge--default"}));
  EXPECT_EQ(state.selected_story_id, "");
}

TEST(ForgetMissingStories, KeepsAnExistingSelection) {
  const testing::FixtureStorybook storybook;
  AppState state;
  state.selected_story_id = "layout-card--default";
  ForgetMissingStories(state, storybook.Get());
  EXPECT_EQ(state.selected_story_id, "layout-card--default");
}

TEST(CanvasOptions, ComparesEveryMember) {
  const CanvasOptions defaults;
  CanvasOptions panned;
  panned.pan.y = 4.0F;
  CanvasOptions framed;
  framed.frame = false;
  EXPECT_EQ(defaults, CanvasOptions{});
  EXPECT_NE(defaults, panned);
  EXPECT_NE(defaults, framed);
}

TEST(Zoom, StepsThroughEveryStopAndStopsAtTheEnds) {
  const std::span<const float> stops = ZoomStops();
  std::vector<float> up{kMinZoom};
  // Bounded, so that a ZoomIn stuck short of the end fails the test rather than hangs it.
  while (up.back() < kMaxZoom && up.size() <= stops.size()) {
    up.push_back(ZoomIn(up.back()));
  }
  EXPECT_EQ(up, std::vector<float>(stops.begin(), stops.end()));
  EXPECT_EQ(ZoomIn(kMaxZoom), kMaxZoom);
  EXPECT_EQ(ZoomOut(kMinZoom), kMinZoom);
  EXPECT_EQ(ZoomOut(1.0F), 0.75F);
}

TEST(Zoom, StopsAreTheDesignedPercentages) {
  std::vector<long> percent;
  for (const float stop : ZoomStops()) {
    percent.push_back(std::lround(stop * 100.0F));
  }
  EXPECT_EQ(percent,
            (std::vector<long>{25, 33, 50, 67, 75, 100, 125, 150, 200, 300, 400, 600, 800}));
}

TEST(Zoom, GoesFromBetweenStopsToTheNextStopInThatDirection) {
  EXPECT_EQ(ZoomIn(1.1F), 1.25F);
  EXPECT_EQ(ZoomOut(1.1F), 1.0F);
  EXPECT_EQ(ZoomIn(0.1F), kMinZoom);
  EXPECT_EQ(ZoomOut(12.0F), kMaxZoom);
}

TEST(Zoom, TreatsANearlyExactStopAsThatStop) {
  EXPECT_EQ(ZoomIn(0.333F), 0.5F);
  EXPECT_EQ(ZoomOut(0.667F), 0.5F);
}

TEST(Zoom, ClampsToTheRangeAndRecoversFromNan) {
  const float nan = std::numeric_limits<float>::quiet_NaN();
  EXPECT_EQ(ClampZoom(0.01F), kMinZoom);
  EXPECT_EQ(ClampZoom(100.0F), kMaxZoom);
  EXPECT_EQ(ClampZoom(1.5F), 1.5F);
  EXPECT_EQ(ClampZoom(nan), 1.0F);
  EXPECT_EQ(ZoomIn(nan), 1.25F);
  EXPECT_EQ(ZoomOut(nan), 0.75F);
}

}  // namespace
}  // namespace dsb::app_ui
