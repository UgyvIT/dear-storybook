#include "number_format.h"

#include <cstdint>
#include <limits>
#include <utility>

#include <gtest/gtest.h>

namespace dsb::controls {
namespace {

using describe::Field;
using describe::FieldKind;
using describe::FieldMeta;

Field Number(FieldKind kind, FieldMeta meta = {}) {
  Field field;
  field.kind = kind;
  field.meta = std::move(meta);
  return field;
}

TEST(StepDecimals, CountsTheDecimalsOfAStep) {
  EXPECT_EQ(StepDecimals(2.0), 0);
  EXPECT_EQ(StepDecimals(0.5), 1);
  EXPECT_EQ(StepDecimals(0.05), 2);
  EXPECT_EQ(StepDecimals(0.125), 3);
  EXPECT_EQ(StepDecimals(1.0 / 3.0), 6);
}

TEST(NumberFormat, PrintsIntegersWhole) {
  EXPECT_EQ(NumberFormat(Number(FieldKind::kInt)), "%lld");
  EXPECT_EQ(NumberFormat(Number(FieldKind::kUInt)), "%llu");
}

TEST(NumberFormat, PrintsFloatsAsShortAsPossibleOrToTheStep) {
  EXPECT_EQ(NumberFormat(Number(FieldKind::kFloat)), "%g");
  EXPECT_EQ(NumberFormat(Number(FieldKind::kFloat, {.step = 0.05})), "%.2f");
  EXPECT_EQ(NumberFormat(Number(FieldKind::kVec2, {.step = 0.5})), "%.1f");
}

// A grid counted from 0.05 in steps of 0.1 has two decimals, though the step has one.
TEST(NumberFormat, ShowsTheDecimalsOfTheMinimumToo) {
  EXPECT_EQ(NumberFormat(Number(FieldKind::kFloat, {.min = 0.05, .step = 0.1})), "%.2f");
  EXPECT_EQ(NumberFormat(Number(FieldKind::kFloat, {.min = 1.0, .step = 0.25})), "%.2f");
}

// Six decimals would show every value of so fine a step as the same.
TEST(NumberFormat, PrintsAStepFinerThanItsDecimalsAsShortAsPossible) {
  EXPECT_EQ(NumberFormat(Number(FieldKind::kFloat, {.step = 2.5e-7})), "%g");
  // Six decimals would not show 2.5e-6 or 1e-7 either.
  EXPECT_EQ(NumberFormat(Number(FieldKind::kFloat, {.step = 2.5e-6})), "%g");
  EXPECT_EQ(NumberFormat(Number(FieldKind::kFloat, {.min = 1e-7, .step = 0.1})), "%g");
  EXPECT_EQ(NumberFormat(Number(FieldKind::kFloat, {.step = 1e-6})), "%.6f");
}

TEST(NumberFormat, AppendsTheUnit) {
  EXPECT_EQ(NumberFormat(Number(FieldKind::kFloat, {.unit = "px"})), "%g px");
  EXPECT_EQ(NumberFormat(Number(FieldKind::kInt, {.unit = "%"})), "%lld %%");
}

TEST(DragSpeed, FollowsTheStepThenTheRange) {
  EXPECT_FLOAT_EQ(DragSpeed({.step = 2.0}, FieldKind::kInt), 2.0F);
  EXPECT_FLOAT_EQ(DragSpeed({.min = 0.0, .max = 400.0}, FieldKind::kFloat), 2.0F);
  EXPECT_FLOAT_EQ(DragSpeed({}, FieldKind::kInt), 1.0F);
  EXPECT_FLOAT_EQ(DragSpeed({}, FieldKind::kFloat), 0.1F);
}

// A speed too large for a float would be infinite, and a drag along the other axis would then
// multiply it by 0 into NaN.
TEST(DragSpeed, FallsBackWhenTheStepOrRangeIsTooLargeForAFloat) {
  constexpr double kMax = std::numeric_limits<double>::max();
  EXPECT_FLOAT_EQ(DragSpeed({.min = 0.0, .max = kMax}, FieldKind::kFloat), 0.1F);
  EXPECT_FLOAT_EQ(DragSpeed({.min = -kMax, .max = kMax}, FieldKind::kInt), 1.0F);
  EXPECT_FLOAT_EQ(DragSpeed({.step = 1e300}, FieldKind::kFloat), 0.1F);
}

// A range too wide for a slider is beyond covering by hand: the type's own speed drags it.
TEST(DragSpeed, TakesOnlyARangeASliderCouldShow) {
  constexpr auto kMaxU64 = static_cast<double>(std::numeric_limits<std::uint64_t>::max());
  EXPECT_FLOAT_EQ(DragSpeed({.min = 0.0, .max = kMaxU64}, FieldKind::kUInt), 1.0F);
  EXPECT_FLOAT_EQ(DragSpeed({.min = 0.0, .max = 2000.0}, FieldKind::kUInt), 10.0F);
}

// 1, 4, 7, 10, 13: steps counted from 0 would be 3, 6, 9 and 12, and give 9 and 6 here.
TEST(SnapToStep, CountsStepsFromTheMinimum) {
  const FieldMeta from_one{.min = 1.0, .max = 13.0, .step = 3.0};
  EXPECT_DOUBLE_EQ(SnapToStep(8.0, from_one), 7.0);
  EXPECT_DOUBLE_EQ(SnapToStep(5.4, from_one), 4.0);
}

TEST(SnapToStep, RoundsToTheDecimalsOfTheStep) {
  EXPECT_DOUBLE_EQ(SnapToStep(0.33, {.step = 0.05}), 0.35);
  EXPECT_DOUBLE_EQ(SnapToStep(0.1 + 0.2, {.step = 0.1}), 0.3);
}

// The grid's values have the minimum's decimals as well: 0.05, 0.15, 0.25, not 0.1, 0.2.
TEST(SnapToStep, KeepsTheDecimalsOfTheMinimum) {
  const FieldMeta odd{.min = 0.05, .max = 1.0, .step = 0.1};
  EXPECT_DOUBLE_EQ(SnapToStep(0.05, odd), 0.05);
  EXPECT_DOUBLE_EQ(SnapToStep(0.16, odd), 0.15);
  EXPECT_DOUBLE_EQ(SnapToStep(0.0, odd), 0.05);
}

// Rounded to six decimals, the steps of so fine a step would fall onto one another.
TEST(SnapToStep, MovesByAStepFinerThanItsDecimals) {
  EXPECT_DOUBLE_EQ(SnapToStep(2.4e-7, {.step = 2.5e-7}), 2.5e-7);
  EXPECT_DOUBLE_EQ(SnapToStep(5.1e-7, {.step = 2.5e-7}), 5e-7);
}

// Rounded to the six decimals counted, the steps of 2.5e-6 came 3, 2 and 3 millionths apart, and
// a minimum of 1e-7 became 0, below itself.
TEST(SnapToStep, KeepsAGridThatRunsPastSixDecimalsExact) {
  EXPECT_DOUBLE_EQ(SnapToStep(7.4e-6, {.step = 2.5e-6}), 7.5e-6);
  EXPECT_DOUBLE_EQ(SnapToStep(-5.0, {.min = 1e-7, .max = 1.0, .step = 0.1}), 1e-7);
}

TEST(SnapToStep, StaysInTheRange) {
  EXPECT_DOUBLE_EQ(SnapToStep(11.9, {.min = 0.0, .max = 10.0, .step = 3.0}), 9.0);
  EXPECT_DOUBLE_EQ(SnapToStep(-4.0, {.min = 0.0, .max = 10.0, .step = 3.0}), 0.0);
}

// 0.3 / 0.1 is 2.9999999999999996 in doubles, and 3 * 0.1 is 0.30000000000000004.
TEST(SnapToStep, ReachesAMaximumOnTheGrid) {
  EXPECT_DOUBLE_EQ(SnapToStep(0.3, {.min = 0.0, .max = 0.3, .step = 0.1}), 0.3);
  EXPECT_DOUBLE_EQ(SnapToStep(0.34, {.min = 0.0, .max = 0.3, .step = 0.1}), 0.3);
  EXPECT_DOUBLE_EQ(SnapToStep(0.7, {.min = 0.0, .max = 0.7, .step = 0.1}), 0.7);
  // Rounded to a step past the maximum, the last step inside is counted by a division: its
  // floor alone gave 0.2.
  EXPECT_DOUBLE_EQ(SnapToStep(0.36, {.min = 0.0, .max = 0.3, .step = 0.1}), 0.3);
  // As at a bottom that the type's lowest value sets.
  EXPECT_DOUBLE_EQ(SnapToStep(-0.36, {.step = 0.1}, -0.3, 0.3), -0.3);
}

// An int8_t holds -128 to 127, which -130 and 130, the nearest steps of 5, are not in.
TEST(SnapToStep, StaysInWhatTheTypeHolds) {
  EXPECT_DOUBLE_EQ(SnapToStep(-128.0, {.step = 5.0}, -128.0, 127.0), -125.0);
  EXPECT_DOUBLE_EQ(SnapToStep(127.0, {.step = 5.0}, -128.0, 127.0), 125.0);
  EXPECT_DOUBLE_EQ(SnapToStep(255.0, {.step = 10.0}, 0.0, 255.0), 250.0);
  EXPECT_DOUBLE_EQ(SnapToStep(12.0, {.min = 10.0, .step = 5.0}, 0.0, 255.0), 10.0);
}

TEST(SnapToStep, LeavesValuesWithoutAStepAlone) {
  EXPECT_DOUBLE_EQ(SnapToStep(0.123, {.min = 0.0, .max = 1.0}), 0.123);
}

TEST(RoundToInteger, RoundsToTheNearestInteger) {
  EXPECT_EQ(RoundToInteger<std::int64_t>(2.5), 3);
  EXPECT_EQ(RoundToInteger<std::int64_t>(-2.4), -2);
  EXPECT_EQ(RoundToInteger<std::uint64_t>(41.6), 42U);
  EXPECT_EQ(RoundToInteger<std::int64_t>(std::numeric_limits<double>::quiet_NaN()), 0);
}

TEST(RoundToInteger, HoldsValuesBeyondTheTypeToItsLimits) {
  using Signed = std::numeric_limits<std::int64_t>;
  using Unsigned = std::numeric_limits<std::uint64_t>;
  EXPECT_EQ(RoundToInteger<std::int64_t>(1e19), Signed::max());
  EXPECT_EQ(RoundToInteger<std::int64_t>(-1e19), Signed::lowest());
  EXPECT_EQ(RoundToInteger<std::uint64_t>(1e20), Unsigned::max());
  EXPECT_EQ(RoundToInteger<std::uint64_t>(-5.0), 0U);
  EXPECT_EQ(RoundToInteger<std::uint64_t>(std::numeric_limits<double>::infinity()),
            Unsigned::max());
}

}  // namespace
}  // namespace dsb::controls
