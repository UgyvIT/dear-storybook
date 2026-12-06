#include "number_format.h"

#include <cstdint>
#include <limits>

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

TEST(SnapToStep, CountsStepsFromTheMinimum) {
  const FieldMeta even{.min = 2.0, .max = 12.0, .step = 2.0};
  EXPECT_DOUBLE_EQ(SnapToStep(7.0, even), 8.0);
  EXPECT_DOUBLE_EQ(SnapToStep(6.9, even), 6.0);
}

TEST(SnapToStep, RoundsToTheDecimalsOfTheStep) {
  EXPECT_DOUBLE_EQ(SnapToStep(0.33, {.step = 0.05}), 0.35);
  EXPECT_DOUBLE_EQ(SnapToStep(0.1 + 0.2, {.step = 0.1}), 0.3);
}

TEST(SnapToStep, StaysInTheRange) {
  EXPECT_DOUBLE_EQ(SnapToStep(11.9, {.min = 0.0, .max = 10.0, .step = 3.0}), 9.0);
  EXPECT_DOUBLE_EQ(SnapToStep(-4.0, {.min = 0.0, .max = 10.0, .step = 3.0}), 0.0);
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
