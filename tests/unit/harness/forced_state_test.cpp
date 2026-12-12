#include "dsb/core/forced_state.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <numeric>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/harness/story_session.h"
#include "dsb/image/image.h"

#include "support/expected_access.h"
#include "test_stories.h"

namespace dsb::harness {
namespace {

using dsb::testing::ValueOf;

// The dark theme's button colours (see default_palette.cpp).
constexpr Rgba8 kButton{.r = 0x25, .g = 0x25, .b = 0x25, .a = 255};
constexpr Rgba8 kButtonHovered{.r = 0x2E, .g = 0x2E, .b = 0x2E, .a = 255};
constexpr Rgba8 kAccent{.r = 0xE0, .g = 0xE0, .b = 0xE0, .a = 255};

// The canvas padding, where the button starts.
constexpr int kPadding = 16;
// A point inside the button's frame padding, clear of its border and label.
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
    config.forced = ValueOf(ParseForcedState(forced));
    std::unique_ptr<StorySession> session = stories_.Session(id, config);
    static_cast<void>(ValueOf(session->Settle()));  // or the tests would read an empty capture
    return session;
  }

  // The number of each frame that Settle draws for the button with `forced`.
  [[nodiscard]] std::vector<int> SettledFrames(std::string_view forced) const {
    SessionConfig config;
    config.forced = ValueOf(ParseForcedState(forced));
    std::vector<int> numbers;
    for (const FrameMetrics& frame :
         ValueOf(stories_.Session("test-label--button", config)->Settle())) {
      numbers.push_back(frame.frame);
    }
    return numbers;
  }

  testing::TestStories stories_;
};

TEST_F(ForcedStateTest, LeavesTheButtonAloneWithoutForcedStates) {
  EXPECT_EQ(Capture("test-label--button", "none").At(kInsideX, kInsideY), kButton);
}

TEST_F(ForcedStateTest, HoversTheTarget) {
  EXPECT_EQ(Capture("test-label--button", "hover").At(kInsideX, kInsideY), kButtonHovered);
}

TEST_F(ForcedStateTest, StoryDefaultMovesThePointerAndSurvivesRestart) {
  const auto session = Settled("test-label--hovered", "none");
  EXPECT_EQ(session->Capture().At(kInsideX, kInsideY), kButtonHovered);
  EXPECT_EQ(testing::LastActionPayload(*session), "hover");
  session->Restart();
  ASSERT_TRUE(session->Settle());
  EXPECT_EQ(session->Capture().At(kInsideX, kInsideY), kButtonHovered);
}

TEST_F(ForcedStateTest, SessionFlagsReplaceTheWholeStoryDefault) {
  const auto session = Settled("test-label--hovered", "error");
  EXPECT_EQ(session->Capture().At(kInsideX, kInsideY), kButton);
  EXPECT_EQ(testing::LastActionPayload(*session), "error");
}

TEST_F(ForcedStateTest, PressesTheTarget) {
  const Rgba8 pressed = Capture("test-label--button", "pressed").At(kInsideX, kInsideY);
  EXPECT_NE(pressed, kButton);
  EXPECT_NE(pressed, kButtonHovered);
  EXPECT_GT(pressed.r, kButtonHovered.r + 40);  // lit by the accent
}

TEST_F(ForcedStateTest, DrawsTheFocusRingAroundTheTarget) {
  // The ring runs around the button, also through the padding left of it, which is otherwise
  // bare surface; the label's own light pixels stay inside the button.
  const auto has_ring = [](const Image& image) {
    for (int y = 0; y < image.Height(); ++y) {
      for (int x = 0; x < kPadding; ++x) {
        if (Near(image.At(x, y), kAccent, 8)) {
          return true;
        }
      }
    }
    return false;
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

// A tooltip needs two frames after the step that unlocks its delay, however few warm-up frames
// are asked for.
TEST_F(ForcedStateTest, ShowsTheTooltipAfterFewWarmUpFrames) {
  SessionConfig config;
  config.forced.hover = true;
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--hint", config);
  ASSERT_TRUE(session->Settle({.warmup_frames = 2}));
  EXPECT_GT(session->ContentRect().Bottom(),
            Settled("test-label--hint", "none")->ContentRect().Bottom());
}

TEST_F(ForcedStateTest, SettlesLongerForHoverAndPress) {
  std::vector<int> longer(static_cast<std::size_t>(RenderOptions{}.warmup_frames + 3));
  std::iota(longer.begin(), longer.end(), 0);
  EXPECT_EQ(SettledFrames("hover"), longer);
  EXPECT_EQ(SettledFrames("pressed"), longer);
}

// A press begins on the third frame: one finds the target, one moves onto it, one presses. The
// long settling step must come after that, however few warm-up frames are asked for, or what
// the press starts would not settle.
TEST_F(ForcedStateTest, SettlesAfterThePressHasBegun) {
  SessionConfig config;
  config.forced.pressed = true;
  const std::unique_ptr<StorySession> session = stories_.Session("test-label--press-timer", config);
  ASSERT_TRUE(session->Settle({.warmup_frames = 2}));
  EXPECT_EQ(testing::LastActionPayload(*session), "10");
}

TEST_F(ForcedStateTest, PassesEveryForcedStateToTheStory) {
  const std::unique_ptr<StorySession> session = Settled("test-label--forced", "loading,error");
  EXPECT_EQ(testing::LastActionPayload(*session), "loading,error");
}

}  // namespace
}  // namespace dsb::harness
