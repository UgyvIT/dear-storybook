#include "dsb/core/forced_state.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/harness/story_session.h"
#include "dsb/image/image.h"

#include "test_stories.h"

namespace dsb::harness {
namespace {

// The dark theme's button colours (see default_palette.cpp).
constexpr Rgba8 kButton{.r = 0x23, .g = 0x28, .b = 0x38, .a = 255};
constexpr Rgba8 kButtonHovered{.r = 0x2C, .g = 0x32, .b = 0x44, .a = 255};
constexpr Rgba8 kAccent{.r = 0x6C, .g = 0x8C, .b = 0xFF, .a = 255};

// A point inside the button's frame padding, clear of its border and label: the button starts
// at the 16 px padding.
constexpr int kInsideX = 20;
constexpr int kInsideY = 20;

bool Near(Rgba8 a, Rgba8 b, int tolerance) {
  return std::abs(a.r - b.r) <= tolerance && std::abs(a.g - b.g) <= tolerance
         && std::abs(a.b - b.b) <= tolerance;
}

class ForcedStateTest : public ::testing::Test {
 protected:
  // The settled capture of `id` with `forced` (a FormatForcedState spelling).
  [[nodiscard]] Image Capture(std::string_view id, std::string_view forced) const {
    return Settled(id, forced)->Capture();
  }

  [[nodiscard]] std::unique_ptr<StorySession> Settled(std::string_view id,
                                                      std::string_view forced) const {
    SessionConfig config;
    config.forced = ParseForcedState(forced).value();
    std::unique_ptr<StorySession> session = stories_.Session(id, config);
    EXPECT_TRUE(session->Settle());
    return session;
  }

  testing::TestStories stories_;
};

TEST_F(ForcedStateTest, LeavesTheButtonAloneWithoutForcedStates) {
  EXPECT_EQ(Capture("test-label--button", "none").At(kInsideX, kInsideY), kButton);
}

TEST_F(ForcedStateTest, HoversTheTarget) {
  EXPECT_EQ(Capture("test-label--button", "hover").At(kInsideX, kInsideY), kButtonHovered);
}

TEST_F(ForcedStateTest, PressesTheTarget) {
  const Rgba8 pressed = Capture("test-label--button", "pressed").At(kInsideX, kInsideY);
  EXPECT_NE(pressed, kButton);
  EXPECT_NE(pressed, kButtonHovered);
  EXPECT_GT(pressed.b, pressed.r + 40);  // tinted with the accent
}

TEST_F(ForcedStateTest, DrawsTheFocusRingAroundTheTarget) {
  const auto has_ring = [](const Image& image) {
    return std::ranges::any_of(image.Pixels(), [](Rgba8 pixel) { return Near(pixel, kAccent, 8); });
  };
  EXPECT_FALSE(has_ring(Capture("test-label--button", "none")));
  EXPECT_TRUE(has_ring(Capture("test-label--button", "focus")));
}

TEST_F(ForcedStateTest, DimsADisabledStory) {
  const Rgba8 disabled = Capture("test-label--button", "disabled").At(kInsideX, kInsideY);
  const Image normal = Capture("test-label--button", "none");
  const Rgba8 surface = normal.At(0, 0);
  EXPECT_GT(disabled.b, surface.b);  // still drawn ...
  EXPECT_LT(disabled.b, kButton.b);  // ... at half opacity
}

TEST_F(ForcedStateTest, PrefersTheMarkedTargetToTheLastItem) {
  const Image hovered = Capture("test-label--marked", "hover");
  EXPECT_EQ(hovered.At(kInsideX, kInsideY), kButtonHovered);  // "First", not the last button
}

TEST_F(ForcedStateTest, ShowsTheTooltipOfAHoveredTarget) {
  const Rect plain = Settled("test-label--hint", "none")->ContentRect();
  const Rect hovered = Settled("test-label--hint", "hover")->ContentRect();
  EXPECT_GT(hovered.Bottom(), plain.Bottom());
}

TEST_F(ForcedStateTest, SettlesLongerForHoverAndPress) {
  SessionConfig config;
  config.forced.hover = true;
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--button", config);
  const Expected<std::vector<FrameMetrics>> frames = session->Settle();
  ASSERT_TRUE(frames);
  EXPECT_EQ(frames->size(), static_cast<std::size_t>(RenderOptions{}.warmup_frames + 3));
  EXPECT_EQ(frames->back().frame, RenderOptions{}.warmup_frames + 2);
}

TEST_F(ForcedStateTest, PassesEveryForcedStateToTheStory) {
  const std::unique_ptr<StorySession> session = Settled("test-label--forced", "loading,error");
  EXPECT_EQ(session->Actions().Entries().back().payload, "loading,error");
}

}  // namespace
}  // namespace dsb::harness
