#include <gtest/gtest.h>

#include "SliderValue.h"
#include "demo/ui/Slider.h"

namespace demo::ui::detail {
namespace {

TEST(SliderValueText, PrintsTheDecimalsOfTheStep) {
  EXPECT_EQ(SliderValueText(0.5F, {.min = 0.0F, .max = 1.0F, .step = 0.25F}), "0.50");
  EXPECT_EQ(SliderValueText(40.0F, {.min = 0.0F, .max = 100.0F, .step = 5.0F}), "40");
  EXPECT_EQ(SliderValueText(0.3F, {.min = 0.0F, .max = 1.0F, .step = 0.1F}), "0.3");
}

TEST(SliderValueText, PrintsContinuousValuesByTheWidthOfTheRange) {
  EXPECT_EQ(SliderValueText(42.4F, {.min = 0.0F, .max = 100.0F}), "42");
  EXPECT_EQ(SliderValueText(0.426F, {.min = 0.0F, .max = 1.0F}), "0.43");
}

TEST(SliderValueText, AppendsTheUnit) {
  EXPECT_EQ(SliderValueText(40.0F, {.min = 0.0F, .max = 100.0F, .step = 1.0F, .unit = "%"}),
            "40 %");
}

}  // namespace
}  // namespace demo::ui::detail
