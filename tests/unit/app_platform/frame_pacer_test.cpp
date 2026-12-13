#include "frame_pacer.h"

#include <chrono>

#include <gtest/gtest.h>

namespace dsb::app_platform {
namespace {

using std::chrono::milliseconds;
using std::chrono::nanoseconds;

constexpr nanoseconds kFastFrame{1'000'000};

// Renders frames until the pacer would wait for input; returns how many it rendered.
int FramesUntilIdle(FramePacer& pacer) {
  int frames = 0;
  while (pacer.EventWait(false) == milliseconds::zero() && frames < 100) {
    (void)pacer.OnFrameRendered(kFastFrame);
    ++frames;
  }
  return frames;
}

TEST(FramePacerTest, RendersTheFirstFramesWithoutWaitingThenWaitsForInput) {
  FramePacer pacer(/*vsync=*/true);
  EXPECT_EQ(FramesUntilIdle(pacer), FramePacer::kFramesAfterActivity);
  EXPECT_EQ(pacer.EventWait(false), FramePacer::kIdleHeartbeat);
}

TEST(FramePacerTest, RendersAFewFramesAfterEachEvent) {
  FramePacer pacer(/*vsync=*/true);
  (void)FramesUntilIdle(pacer);
  pacer.OnActivity();
  EXPECT_EQ(FramesUntilIdle(pacer), FramePacer::kFramesAfterActivity);
}

TEST(FramePacerTest, NeverWaitsWhileTheClientWantsContinuousFrames) {
  FramePacer pacer(/*vsync=*/true);
  (void)FramesUntilIdle(pacer);
  for (int frame = 0; frame < 10; ++frame) {
    EXPECT_EQ(pacer.EventWait(true), milliseconds::zero());
    (void)pacer.OnFrameRendered(kFastFrame);
  }
}

TEST(FramePacerTest, DueOnEveryRefreshWhileFramesAreWanted) {
  FramePacer pacer(/*vsync=*/true);
  EXPECT_TRUE(pacer.FrameDue(false, nanoseconds::zero()));
  (void)FramesUntilIdle(pacer);
  EXPECT_TRUE(pacer.FrameDue(true, nanoseconds::zero()));
  pacer.OnActivity();
  EXPECT_TRUE(pacer.FrameDue(false, nanoseconds::zero()));
}

TEST(FramePacerTest, DueOncePerHeartbeatWhileIdle) {
  FramePacer pacer(/*vsync=*/true);
  (void)FramesUntilIdle(pacer);
  EXPECT_FALSE(pacer.FrameDue(false, FramePacer::kIdleHeartbeat - nanoseconds(1)));
  EXPECT_TRUE(pacer.FrameDue(false, FramePacer::kIdleHeartbeat));
}

TEST(FramePacerTest, LeavesPacingToVsyncWhenItIsOn) {
  FramePacer pacer(/*vsync=*/true);
  EXPECT_EQ(pacer.OnFrameRendered(kFastFrame), nanoseconds::zero());
}

TEST(FramePacerTest, ScrollBudgetExpiresEvenWithContinuousRendering) {
  FramePacer pacer(false);
  (void)FramesUntilIdle(pacer);
  pacer.OnScroll();
  EXPECT_LT(FramePacer::kScrollFrameTime, std::chrono::duration<double>(1.0 / 144.0));
  for (int i = 0; i < FramePacer::kFramesAfterActivity; ++i) {
    EXPECT_EQ(pacer.EventWait(false), milliseconds::zero());
    EXPECT_EQ(pacer.OnFrameRendered(kFastFrame), FramePacer::kScrollFrameTime - kFastFrame);
  }
  EXPECT_EQ(pacer.EventWait(false), FramePacer::kIdleHeartbeat);
  EXPECT_EQ(pacer.OnFrameRendered(kFastFrame), FramePacer::kMinFrameTime - kFastFrame);
}

TEST(FramePacerTest, ScrollingNeverSleepsAfterASlowFrameOrASynchronizedSwap) {
  FramePacer fallback(false);
  fallback.OnScroll();
  EXPECT_EQ(fallback.OnFrameRendered(FramePacer::kScrollFrameTime), nanoseconds::zero());
  FramePacer synced(true);
  synced.OnScroll();
  EXPECT_EQ(synced.OnFrameRendered(kFastFrame), nanoseconds::zero());
}

TEST(FramePacerTest, CapsTheFrameRateWithoutVsync) {
  FramePacer pacer(/*vsync=*/false);
  EXPECT_EQ(pacer.OnFrameRendered(kFastFrame), FramePacer::kMinFrameTime - kFastFrame);
  EXPECT_EQ(pacer.OnFrameRendered(FramePacer::kMinFrameTime), nanoseconds::zero());
  EXPECT_EQ(pacer.OnFrameRendered(2 * FramePacer::kMinFrameTime), nanoseconds::zero());
}

}  // namespace
}  // namespace dsb::app_platform
