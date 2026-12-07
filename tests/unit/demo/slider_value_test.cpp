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

// 0.0005 is within 1e-3 of a whole number already, and printed every value as "0".
TEST(SliderValueText, PrintsTheDecimalsOfAStepBelowAThousandth) {
  EXPECT_EQ(SliderValueText(0.0015F, {.min = 0.0F, .max = 0.01F, .step = 0.0005F}), "0.0015");
  EXPECT_EQ(SliderValueText(0.002F, {.min = 0.0F, .max = 0.01F, .step = 0.001F}), "0.002");
}

// A fraction of a large step is no rounding error of a float: 1000.25 is not 1000.
TEST(SliderValueText, PrintsTheFractionOfALargeStep) {
  EXPECT_EQ(SliderValueText(1000.25F, {.min = 0.0F, .max = 10000.0F, .step = 1000.25F}),
            "1000.25");
  EXPECT_EQ(SliderValueText(4.001F, {.min = 0.0F, .max = 10.0F, .step = 2.0005F}), "4.0010");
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
