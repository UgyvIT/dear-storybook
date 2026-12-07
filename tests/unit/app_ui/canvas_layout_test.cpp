#include "canvas_layout.h"

#include <optional>

#include <gtest/gtest.h>

#include "dsb/harness/frame_input.h"

namespace dsb::app_ui {
namespace {

constexpr CanvasArea kArea{.min = ImVec2(100.0F, 50.0F), .max = ImVec2(900.0F, 650.0F)};

TEST(FitZoom, ShrinksALargeImageAndKeepsASmallOneAtItsSize) {
  EXPECT_FLOAT_EQ(FitZoom(ImVec2(800.0F, 600.0F), ImVec2(1520.0F, 1120.0F), 20.0F), 0.5F);
  EXPECT_FLOAT_EQ(FitZoom(ImVec2(800.0F, 600.0F), ImVec2(120.0F, 40.0F), 20.0F), 1.0F);
  EXPECT_FLOAT_EQ(FitZoom(ImVec2(800.0F, 600.0F), ImVec2(), 20.0F), 1.0F);
  EXPECT_FLOAT_EQ(FitZoom(ImVec2(10.0F, 10.0F), ImVec2(4000.0F, 4000.0F), 20.0F), kMinZoom);
}

TEST(LayoutCanvas, CentresTheImageOnWholePixels) {
  const CanvasLayout layout =
      LayoutCanvas(kArea, ImVec2(121.0F, 41.0F), CanvasOptions{.fit = true}, kFitMargin);
  EXPECT_EQ(layout.transform.zoom, 1.0F);
  EXPECT_EQ(layout.transform.origin.x, 440.0F);  // 500 - 60.5, rounded
  EXPECT_EQ(layout.transform.origin.y, 330.0F);  // 350 - 20.5, rounded
  EXPECT_TRUE(layout.Contains(ImVec2(500.0F, 350.0F)));
  EXPECT_FALSE(layout.Contains(ImVec2(300.0F, 350.0F)));
}

TEST(LayoutCanvas, AppliesZoomAndPanWhenNotFitting) {
  const CanvasLayout layout = LayoutCanvas(
      kArea, ImVec2(100.0F, 50.0F),
      CanvasOptions{.zoom = 2.0F, .fit = false, .pan = ImVec2(30.0F, -10.0F)}, kFitMargin);
  EXPECT_EQ(layout.transform.zoom, 2.0F);
  EXPECT_EQ(layout.size.x, 200.0F);
  EXPECT_EQ(layout.transform.origin.x, 430.0F);  // 500 + 30 - 100
  EXPECT_EQ(layout.transform.origin.y, 290.0F);  // 350 - 10 - 50
}

TEST(ZoomAt, KeepsThePixelUnderTheCursorInPlace) {
  CanvasOptions options{.zoom = 1.0F, .fit = false};
  const CanvasLayout before = LayoutCanvas(kArea, ImVec2(200.0F, 100.0F), options, kFitMargin);
  const ImVec2 cursor(420.0F, 320.0F);
  const ImVec2 story = before.transform.ToStory(cursor);
  ZoomAt(options, kArea, before, cursor, 2.0F);
  EXPECT_FALSE(options.fit);
  EXPECT_EQ(options.zoom, 2.0F);
  const CanvasLayout after = LayoutCanvas(kArea, ImVec2(200.0F, 100.0F), options, kFitMargin);
  const ImVec2 moved = after.transform.ToScreen(story);
  EXPECT_NEAR(moved.x, cursor.x, 1.0F);
  EXPECT_NEAR(moved.y, cursor.y, 1.0F);
}

// A picture held at an earlier size (CanvasPanel::LayOut) is placed by that size, whatever a
// popup grew it to since: the next layout of the same placed size keeps the pixel in place.
TEST(ZoomAt, FollowsThePlacedSizeOfAHeldPicture) {
  CanvasOptions options{.zoom = 1.0F, .fit = false};
  const ImVec2 held(200.0F, 100.0F);
  CanvasLayout before = LayoutCanvas(kArea, held, options, kFitMargin);
  before.size = ImVec2(400.0F, 300.0F);  // the picture now
  const ImVec2 cursor(420.0F, 320.0F);
  const ImVec2 story = before.transform.ToStory(cursor);
  ZoomAt(options, kArea, before, cursor, 2.0F);
  const ImVec2 moved = LayoutCanvas(kArea, held, options, kFitMargin).transform.ToScreen(story);
  EXPECT_NEAR(moved.x, cursor.x, 1.0F);
  EXPECT_NEAR(moved.y, cursor.y, 1.0F);
}

TEST(StoryPixelAt, MapsTheScreenToStoryPixels) {
  const CanvasLayout layout{.transform = {.origin = ImVec2(100.0F, 50.0F), .zoom = 2.0F},
                            .size = ImVec2(20.0F, 10.0F)};
  const ImVec2 picture(10.0F, 5.0F);
  EXPECT_EQ(StoryPixelAt(layout, picture, ImVec2(100.0F, 50.0F)), (StoryPixel{.x = 0, .y = 0}));
  EXPECT_EQ(StoryPixelAt(layout, picture, ImVec2(105.5F, 53.9F)), (StoryPixel{.x = 2, .y = 1}));
  EXPECT_EQ(StoryPixelAt(layout, picture, ImVec2(119.9F, 59.9F)), (StoryPixel{.x = 9, .y = 4}));
  EXPECT_EQ(StoryPixelAt(layout, picture, ImVec2(120.0F, 55.0F)), std::nullopt);
  EXPECT_EQ(StoryPixelAt(layout, picture, ImVec2(99.0F, 55.0F)), std::nullopt);
}

TEST(StoryPixelDensity, FollowsTheZoomWithinItsLimits) {
  const ImVec2 badge(124.0F, 46.0F);
  EXPECT_FLOAT_EQ(StoryPixelDensity(0.5F, 1.0F, badge), 1.0F);  // never below 1
  EXPECT_FLOAT_EQ(StoryPixelDensity(3.0F, 1.0F, badge), 3.0F);
  EXPECT_FLOAT_EQ(StoryPixelDensity(2.0F, 2.0F, badge), 4.0F);  // a HiDPI screen counts too
  EXPECT_FLOAT_EQ(StoryPixelDensity(8.0F, 1.0F, badge), harness::kMaxPixelDensity);
}

TEST(StoryPixelDensity, StaysWithinThePixelBudget) {
  const ImVec2 desktop(1920.0F, 1080.0F);
  const float density = StoryPixelDensity(4.0F, 1.0F, desktop);
  EXPECT_LT(density, 2.0F);
  EXPECT_LE(desktop.x * desktop.y * density * density, kMaxStoryPixels * 1.001F);
}

}  // namespace
}  // namespace dsb::app_ui
