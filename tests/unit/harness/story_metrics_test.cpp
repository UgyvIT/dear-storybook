#include "story_metrics.h"

#include <cstdint>
#include <initializer_list>
#include <vector>

#include <gtest/gtest.h>

namespace dsb::harness {
namespace {

std::vector<FrameMetrics> WithTimes(std::initializer_list<std::int64_t> times) {
  std::vector<FrameMetrics> frames;
  for (const std::int64_t time : times) {
    frames.push_back({.render_time_us = time});
  }
  return frames;
}

TEST(MedianRenderTime, IsZeroWithoutFrames) {
  EXPECT_EQ(MedianRenderTime({}), 0);
}

TEST(MedianRenderTime, TakesTheMiddleOfAnOddCount) {
  EXPECT_EQ(MedianRenderTime(WithTimes({900, 12, 10})), 12);  // the slow first frame is ignored
}

TEST(MedianRenderTime, AveragesTheMiddleTwoOfAnEvenCount) {
  EXPECT_EQ(MedianRenderTime(WithTimes({40, 10, 20, 30})), 25);
}

}  // namespace
}  // namespace dsb::harness
