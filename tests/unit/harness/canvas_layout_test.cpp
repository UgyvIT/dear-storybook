#include "canvas_layout.h"

#include <gtest/gtest.h>

#include "dsb/core/decorators.h"
#include "dsb/image/image.h"

namespace dsb::harness {
namespace {

SessionConfig WithViewport(int width, int height, int scale_percent = 100) {
  SessionConfig config;
  config.mode.viewport = Viewport{.width = width, .height = height};
  config.mode.scale_percent = scale_percent;
  return config;
}

TEST(CanvasLayout, GivesAnAutoViewportTheLargestCanvas) {
  const CanvasLayout layout = ResolveCanvasLayout(SessionConfig{}, Decorators{});
  EXPECT_TRUE(layout.auto_size);
  EXPECT_EQ(layout.width, 1280);
  EXPECT_EQ(layout.height, 800);
  EXPECT_EQ(layout.padding, kDefaultPadding);
  EXPECT_EQ(layout.background, "surface");
  EXPECT_FALSE(layout.container_width.has_value());
}

TEST(CanvasLayout, SizesTheCanvasToAFixedViewportTimesTheScale) {
  const CanvasLayout layout = ResolveCanvasLayout(WithViewport(390, 844, 150), Decorators{});
  EXPECT_FALSE(layout.auto_size);
  EXPECT_EQ(layout.width, 585);
  EXPECT_EQ(layout.height, 1266);
  EXPECT_EQ(layout.scale, 1.5F);
  EXPECT_EQ(layout.padding, 24.0F);
}

TEST(CanvasLayout, KeepsTheCanvasWithinTheImageLimit) {
  const CanvasLayout layout = ResolveCanvasLayout(WithViewport(8192, 8192, 400), Decorators{});
  EXPECT_EQ(layout.width, kMaxImageExtent);
  EXPECT_EQ(layout.height, kMaxImageExtent);
}

TEST(CanvasLayout, LetsTheSessionOverrideTheDecorators) {
  const Decorators decorators{.background = "sunken", .padding = 4.0F, .container_width = 300.0F};
  const CanvasLayout from_story = ResolveCanvasLayout(SessionConfig{}, decorators);
  EXPECT_EQ(from_story.background, "sunken");
  EXPECT_EQ(from_story.padding, 4.0F);
  EXPECT_EQ(from_story.container_width, 300.0F);

  SessionConfig config;
  config.background = "transparent";
  config.padding = 0.0F;
  const CanvasLayout from_session = ResolveCanvasLayout(config, decorators);
  EXPECT_EQ(from_session.background, "transparent");
  EXPECT_EQ(from_session.padding, 0.0F);
}

TEST(CanvasLayout, ScalesPaddingAndContainerToWholePixels) {
  SessionConfig config;
  config.mode.scale_percent = 125;
  const CanvasLayout layout =
      ResolveCanvasLayout(config, Decorators{.padding = 10.0F, .container_width = 201.0F});
  EXPECT_EQ(layout.padding, 13.0F);  // 12.5 rounded
  EXPECT_EQ(layout.container_width, 251.0F);
}

TEST(ModeScale, ClampsToTheSupportedRange) {
  EXPECT_EQ(ModeScale(Mode{.scale_percent = 200}), 2.0F);
  EXPECT_EQ(ModeScale(Mode{.scale_percent = 0}), kMinScalePercent / 100.0F);
  EXPECT_EQ(ModeScale(Mode{.scale_percent = 9999}), kMaxScalePercent / 100.0F);
}

}  // namespace
}  // namespace dsb::harness
