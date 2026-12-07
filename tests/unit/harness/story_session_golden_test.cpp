#include <memory>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/harness/story_session.h"

#include "support/golden_image.h"
#include "test_stories.h"

namespace dsb::harness {
namespace {

class StorySessionGoldenTest : public ::testing::Test {
 protected:
  [[nodiscard]] Image Capture(std::string_view id, const SessionConfig& config = {}) const {
    const std::unique_ptr<StorySession> session = stories_.Session(id, config);
    const Expected<std::vector<FrameMetrics>> settled = session->Settle();
    EXPECT_TRUE(settled);
    return session->Capture();
  }

  testing::TestStories stories_;
};

// Auto viewport: the story window and the tooltip it opens, plus the padding, on "surface".
TEST_F(StorySessionGoldenTest, CropsAnAutoViewportToTheStoryAndItsPopups) {
  EXPECT_TRUE(testing::MatchesGoldenImage("harness/session_auto_tooltip.png",
                                          Capture("test-label--tooltip")));
}

// Fixed viewport: the whole canvas, the story inset by the padding, its container width and
// its "sunken" decorator, in the light theme at 150%.
TEST_F(StorySessionGoldenTest, DrawsAFixedViewportWhole) {
  SessionConfig config;
  config.mode.theme = "light";
  config.mode.scale_percent = 150;
  config.mode.viewport = Viewport{.width = 320, .height = 80};
  EXPECT_TRUE(testing::MatchesGoldenImage("harness/session_fixed_card.png",
                                          Capture("test-card--default", config)));
}

}  // namespace
}  // namespace dsb::harness
