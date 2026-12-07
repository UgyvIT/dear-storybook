#include "scissor.h"

#include <limits>

#include <gtest/gtest.h>

#include "support/image_matchers.h"

namespace dsb::render {
namespace {

constexpr Rect kTarget{0, 0, 100, 80};

TEST(ScissorRect, MapsTheClipRectangle) {
  EXPECT_EQ(ScissorRect({10, 20, 50, 60}, 0, 0, 1, 1, kTarget), (Rect{10, 20, 40, 40}));
}

TEST(ScissorRect, SubtractsTheDisplayPosition) {
  EXPECT_EQ(ScissorRect({110, 220, 150, 260}, 100, 200, 1, 1, kTarget), (Rect{10, 20, 40, 40}));
}

TEST(ScissorRect, AppliesTheFramebufferScale) {
  EXPECT_EQ(ScissorRect({10, 10, 30, 20}, 0, 0, 2, 2, kTarget), (Rect{20, 20, 40, 20}));
}

TEST(ScissorRect, TruncatesLikeTheGlBackend) {
  // x = (int)10.7, width = (int)(30.2 - 10.7): the size is truncated after subtracting. GL counts
  // rows from the bottom of a framebuffer h high: its y is (int)(h - 9.4), h - 10, so the rows
  // from the top start at 10 - (int)(9.4 - 5.5), 7.
  EXPECT_EQ(ScissorRect({10.7F, 5.5F, 30.2F, 9.4F}, 0, 0, 1, 1, kTarget), (Rect{10, 7, 19, 3}));
}

TEST(ScissorRect, ClipsToTheTarget) {
  EXPECT_EQ(ScissorRect({-50, -50, 500, 500}, 0, 0, 1, 1, kTarget), kTarget);
  EXPECT_EQ(ScissorRect({90, 70, 120, 90}, 0, 0, 1, 1, kTarget), (Rect{90, 70, 10, 10}));
}

TEST(ScissorRect, IsEmptyForInvertedOrDegenerateClips) {
  EXPECT_TRUE(ScissorRect({50, 10, 40, 20}, 0, 0, 1, 1, kTarget).Empty());
  EXPECT_TRUE(ScissorRect({10, 10, 10, 20}, 0, 0, 1, 1, kTarget).Empty());
  EXPECT_TRUE(ScissorRect({200, 200, 300, 300}, 0, 0, 1, 1, kTarget).Empty());
}

TEST(ScissorRect, SurvivesHugeAndNonFiniteValues) {
  constexpr float kMax = std::numeric_limits<float>::max();
  EXPECT_EQ(ScissorRect({-kMax, -kMax, kMax, kMax}, 0, 0, 1, 1, kTarget), kTarget);
  const float nan = std::numeric_limits<float>::quiet_NaN();
  EXPECT_TRUE(ScissorRect({nan, 0, 10, 10}, 0, 0, 1, 1, kTarget).Empty());
}

}  // namespace
}  // namespace dsb::render
