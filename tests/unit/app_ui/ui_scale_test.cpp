#include "ui_scale.h"

#include <gtest/gtest.h>

namespace dsb::app_ui {
namespace {

TEST(UiScale, StepsUpAndDownThroughTheSteps) {
  EXPECT_EQ(LargerUiScale(100), 110);
  EXPECT_EQ(LargerUiScale(110), 125);
  EXPECT_EQ(SmallerUiScale(125), 110);
  EXPECT_EQ(SmallerUiScale(100), 90);
}

TEST(UiScale, StopsAtTheEnds) {
  EXPECT_EQ(LargerUiScale(200), 200);
  EXPECT_EQ(LargerUiScale(500), 200);
  EXPECT_EQ(SmallerUiScale(80), 80);
  EXPECT_EQ(SmallerUiScale(10), 80);
}

TEST(UiScale, AValueBetweenStepsGoesToTheNearestStepInTheDirection) {
  EXPECT_EQ(LargerUiScale(115), 125);
  EXPECT_EQ(SmallerUiScale(115), 110);
}

TEST(UiScale, KnowsItsSteps) {
  EXPECT_TRUE(IsUiScaleStep(125));
  EXPECT_FALSE(IsUiScaleStep(120));
}

TEST(UiScale, MultipliesTheContentScale) {
  EXPECT_FLOAT_EQ(InterfaceScale(1.0F, 125), 1.25F);
  EXPECT_FLOAT_EQ(InterfaceScale(2.0F, 110), 2.2F);
}

}  // namespace
}  // namespace dsb::app_ui
