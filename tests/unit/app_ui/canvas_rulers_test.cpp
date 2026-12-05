#include "canvas_rulers.h"

#include <vector>

#include <gtest/gtest.h>

namespace dsb::app_ui {
namespace {

TEST(ChooseRulerScale, LabelsLessOftenAsTheZoomShrinks) {
  EXPECT_EQ(ChooseRulerScale(1.0F, 50.0F, 8.0F), (RulerScale{.minor = 10, .major = 50}));
  EXPECT_EQ(ChooseRulerScale(1.0F, 50.0F, 5.0F), (RulerScale{.minor = 5, .major = 50}));
  EXPECT_EQ(ChooseRulerScale(4.0F, 50.0F, 5.0F), (RulerScale{.minor = 2, .major = 20}));
  EXPECT_EQ(ChooseRulerScale(8.0F, 50.0F, 5.0F), (RulerScale{.minor = 1, .major = 10}));
  EXPECT_EQ(ChooseRulerScale(0.25F, 50.0F, 5.0F), (RulerScale{.minor = 20, .major = 200}));
}

TEST(RulerTicks, MarksStoryPixelsFromTheImageOrigin) {
  const std::vector<RulerTick> ticks =
      RulerTicks(100.0F, 2.0F, 90.0F, 200.0F, {.minor = 10, .major = 50});
  ASSERT_FALSE(ticks.empty());
  EXPECT_EQ(ticks.front(), (RulerTick{.screen = 100.0F, .value = 0, .major = true}));
  EXPECT_EQ(ticks.at(1), (RulerTick{.screen = 120.0F, .value = 10, .major = false}));
  EXPECT_EQ(ticks.back(), (RulerTick{.screen = 200.0F, .value = 50, .major = true}));
}

TEST(RulerTicks, CountsBackwardsLeftOfTheImage) {
  const std::vector<RulerTick> ticks =
      RulerTicks(100.0F, 1.0F, 40.0F, 100.0F, {.minor = 10, .major = 50});
  ASSERT_FALSE(ticks.empty());
  EXPECT_EQ(ticks.front().value, -60);
  EXPECT_TRUE(ticks.at(1).major);  // -50
}

TEST(RulerTicks, IsEmptyForADegenerateRange) {
  EXPECT_TRUE(RulerTicks(0.0F, 1.0F, 10.0F, 10.0F, {}).empty());
  EXPECT_TRUE(RulerTicks(0.0F, 0.0F, 0.0F, 10.0F, {}).empty());
}

}  // namespace
}  // namespace dsb::app_ui
