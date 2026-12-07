// PlanSettling: how many frames settle a story, and which one takes the long time step.

#include <gtest/gtest.h>

#include "frame_driver.h"

namespace dsb::harness {
namespace {

::testing::AssertionResult Plans(int warmup_frames, int extra_frames, SettlePlan expected) {
  const SettlePlan plan = PlanSettling(warmup_frames, extra_frames);
  if (plan.frames == expected.frames && plan.settle == expected.settle) {
    return ::testing::AssertionSuccess();
  }
  return ::testing::AssertionFailure()
         << "warm-up " << warmup_frames << ", extra " << extra_frames << ": " << plan.frames
         << " frames settling on " << plan.settle << ", not " << expected.frames << " settling on "
         << expected.settle;
}

TEST(PlanSettling, SettlesOnTheThirdFrameFromTheEndButNeverTheFirst) {
  EXPECT_TRUE(Plans(10, 0, {.frames = 10, .settle = 7}));
  EXPECT_TRUE(Plans(4, 0, {.frames = 4, .settle = 1}));
  EXPECT_TRUE(Plans(3, 0, {.frames = 3, .settle = 1}));
}

// An auto-sized window measures itself in the first frame, so two frames run at least.
TEST(PlanSettling, RunsTwoFramesAtLeast) {
  EXPECT_TRUE(Plans(2, 0, {.frames = 2, .settle = 1}));
  EXPECT_TRUE(Plans(1, 0, {.frames = 2, .settle = 1}));
  EXPECT_TRUE(Plans(-5, 0, {.frames = 2, .settle = 1}));
}

// A forced press begins on the third frame; the step comes after it, with two frames left.
TEST(PlanSettling, SettlesAForcedPressAfterItBeganWithTwoFramesLeft) {
  EXPECT_TRUE(Plans(3, 3, {.frames = 6, .settle = 3}));
  EXPECT_TRUE(Plans(2, 3, {.frames = 6, .settle = 3}));
  EXPECT_TRUE(Plans(10, 3, {.frames = 13, .settle = 10}));
}

}  // namespace
}  // namespace dsb::harness
