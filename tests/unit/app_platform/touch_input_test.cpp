// What the main loop does with finger events: hands them to a client that takes touches, and
// makes a mouse of them for one that does not. Synthetic SDL finger events on SDL's offscreen
// video driver (no window appears on the desktop).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_video.h>

#include "dsb/app_platform/platform_client.h"

#include "shell_fixture.h"
#include "support/found.h"

namespace dsb::app_platform {
namespace {

using Phase = TouchEvent::Phase;

// Animates, so that every refresh renders a frame; records what each frame saw of the mouse,
// and the touches when it takes them.
class TouchClient final : public PlatformClient {
 public:
  explicit TouchClient(bool takes_touches) : takes_touches_(takes_touches) {}

  struct Mouse {
    bool valid = false;
    ImVec2 position;
    bool down = false;
    ImGuiMouseSource source = ImGuiMouseSource_Mouse;
  };

  void Setup(float /*content_scale*/) override {}
  void Frame() override {
    const ImGuiIO& io = ImGui::GetIO();
    mouse_.push_back({.valid = ImGui::IsMousePosValid(),
                      .position = io.MousePos,
                      .down = io.MouseDown[ImGuiMouseButton_Left],
                      .source = io.MouseSource});
  }
  [[nodiscard]] bool WantsContinuousFrames() const override { return true; }
  [[nodiscard]] bool Touch(const TouchEvent& event) override {
    touches_.push_back(event);
    return takes_touches_;
  }

  [[nodiscard]] const std::vector<TouchEvent>& Touches() const { return touches_; }
  [[nodiscard]] const std::vector<Mouse>& Frames() const { return mouse_; }
  [[nodiscard]] const Mouse& LastFrame() const {
    return dsb::testing::Found(mouse_.empty() ? nullptr : &mouse_.back(), "frame drawn");
  }
  // The first frame from `first` on in which the left button is up; null when there is none.
  [[nodiscard]] const Mouse* FirstRelease(std::size_t first) const {
    for (std::size_t frame = first; frame < mouse_.size(); ++frame) {
      if (!mouse_[frame].down) {
        return &mouse_[frame];
      }
    }
    return nullptr;
  }

 private:
  bool takes_touches_;
  std::vector<TouchEvent> touches_;
  std::vector<Mouse> mouse_;
};

class TouchInputTest : public OffscreenShellTest {
 protected:
  // A finger event at a fraction of the window's size, as SDL reports them. SDL sends one for
  // no window (0) from a device with no place on the screen, such as a macOS trackpad.
  void Push(SDL_EventType type, std::uint64_t finger, float x, float y) {
    Push(type, finger, x, y, SDL_GetWindowID(&Window()));
  }
  static void Push(SDL_EventType type, std::uint64_t finger, float x, float y,
                   SDL_WindowID window) {
    SDL_Event event{};
    event.tfinger.type = type;
    event.tfinger.touchID = 1;
    event.tfinger.fingerID = finger;
    event.tfinger.x = x;
    event.tfinger.y = y;
    event.tfinger.windowID = window;
    if (!SDL_PushEvent(&event)) {
      throw std::runtime_error(std::string("SDL_PushEvent failed: ") + SDL_GetError());
    }
  }

  // Where a finger at those fractions of the window is, in window coordinates.
  [[nodiscard]] ImVec2 At(float x, float y) const {
    int width = 0;
    int height = 0;
    SDL_GetWindowSize(&Window(), &width, &height);
    return {x * static_cast<float>(width), y * static_cast<float>(height)};
  }

  // Expects `touch` to be the `phase` of `finger` at those fractions of the window.
  void ExpectTouch(const TouchEvent& touch, Phase phase, std::int64_t finger, float x,
                   float y) const {
    EXPECT_EQ(touch.phase, phase) << "finger " << finger;
    EXPECT_EQ(touch.finger, finger);
    EXPECT_FLOAT_EQ(touch.x, At(x, y).x) << "finger " << finger;
    EXPECT_FLOAT_EQ(touch.y, At(x, y).y) << "finger " << finger;
  }

  // A client that takes no touches, its loop, and the first finger held down in the middle.
  struct Held {
    explicit Held(TouchInputTest& test) : loop(test.Loop(client)) {
      test.Push(SDL_EVENT_FINGER_DOWN, 1, 0.5F, 0.5F);
      Settle(loop);
    }
    TouchClient client{/*takes_touches=*/false};
    MainLoop loop;
  };

  // Dear ImGui applies at most one change of each kind per frame, and a touch press a frame
  // after the finger's position: a few frames apply everything pushed. These helpers throw,
  // which ends the test, where an ASSERT would end only the helper and leave the test to read
  // frames that were never drawn.
  static void Settle(MainLoop& loop) {
    for (int frame = 0; frame < 4; ++frame) {
      if (!loop.Refresh()) {
        throw std::runtime_error("the main loop quit during a refresh");
      }
    }
  }
};

TEST_F(TouchInputTest, AsksSdlForNoMouseFromFingers) {
  if (!Open(Options())) {
    GTEST_SKIP() << skip_reason_;
  }
  EXPECT_FALSE(SDL_GetHintBoolean(SDL_HINT_TOUCH_MOUSE_EVENTS, true));
  EXPECT_FALSE(SDL_GetHintBoolean(SDL_HINT_MOUSE_TOUCH_EVENTS, true));
}

// A pen reaches the client as a mouse, as SDL makes it by default: not as a finger as well.
TEST_F(TouchInputTest, AsksSdlForNoFingersFromAPen) {
  if (!Open(Options())) {
    GTEST_SKIP() << skip_reason_;
  }
  EXPECT_FALSE(SDL_GetHintBoolean(SDL_HINT_PEN_TOUCH_EVENTS, true));
}

// Fingers on a trackpad are where the pad is touched, not the window; the pointer they move
// arrives as a mouse.
TEST_F(TouchInputTest, TakesNoFingersOfNoWindow) {
  if (!Open(Options())) {
    GTEST_SKIP() << skip_reason_;
  }
  TouchClient client(/*takes_touches=*/false);
  MainLoop loop = Loop(client);
  Push(SDL_EVENT_FINGER_DOWN, 1, 0.5F, 0.5F, /*window=*/0);
  Settle(loop);
  EXPECT_TRUE(client.Touches().empty());
  EXPECT_FALSE(client.LastFrame().down);
}

TEST_F(TouchInputTest, HandsFingersToTheClientInWindowCoordinates) {
  if (!Open(Options())) {
    GTEST_SKIP() << skip_reason_;
  }
  TouchClient client(/*takes_touches=*/true);
  MainLoop loop = Loop(client);
  Push(SDL_EVENT_FINGER_DOWN, 7, 0.5F, 0.25F);
  Push(SDL_EVENT_FINGER_MOTION, 7, 0.75F, 0.5F);
  Push(SDL_EVENT_FINGER_UP, 7, 0.75F, 0.5F);
  Push(SDL_EVENT_FINGER_CANCELED, 8, 0.0F, 0.0F);
  Settle(loop);

  const std::vector<TouchEvent>& touches = client.Touches();
  ASSERT_EQ(touches.size(), 4U);
  ExpectTouch(touches[0], Phase::kDown, 7, 0.5F, 0.25F);
  ExpectTouch(touches[1], Phase::kMove, 7, 0.75F, 0.5F);
  ExpectTouch(touches[2], Phase::kUp, 7, 0.75F, 0.5F);
  ExpectTouch(touches[3], Phase::kCancel, 8, 0.0F, 0.0F);
  // The client took them: no mouse.
  EXPECT_TRUE(std::ranges::none_of(client.Frames(), &TouchClient::Mouse::down));
}

TEST_F(TouchInputTest, MakesAMouseOfTheFirstFingerForAClientThatTakesNoTouches) {
  if (!Open(Options())) {
    GTEST_SKIP() << skip_reason_;
  }
  const Held held(*this);
  const TouchClient::Mouse& mouse = held.client.LastFrame();
  EXPECT_TRUE(mouse.down);
  EXPECT_FLOAT_EQ(mouse.position.x, At(0.5F, 0.5F).x);
  EXPECT_FLOAT_EQ(mouse.position.y, At(0.5F, 0.5F).y);
  EXPECT_EQ(mouse.source, ImGuiMouseSource_TouchScreen);
}

TEST_F(TouchInputTest, LetsNoSecondFingerMoveTheMouseTheFirstHolds) {
  if (!Open(Options())) {
    GTEST_SKIP() << skip_reason_;
  }
  Held held(*this);
  Push(SDL_EVENT_FINGER_DOWN, 2, 0.1F, 0.1F);
  Push(SDL_EVENT_FINGER_MOTION, 2, 0.2F, 0.2F);
  Settle(held.loop);
  EXPECT_FLOAT_EQ(held.client.LastFrame().position.x, At(0.5F, 0.5F).x);
}

// Released where the finger lifted, then the mouse leaves: nothing stays hovered under a finger
// that is gone.
TEST_F(TouchInputTest, ReleasesTheMouseWhereTheFingerLiftedThenLetsItLeave) {
  if (!Open(Options())) {
    GTEST_SKIP() << skip_reason_;
  }
  Held held(*this);
  Push(SDL_EVENT_FINGER_MOTION, 1, 0.25F, 0.5F);
  Push(SDL_EVENT_FINGER_UP, 1, 0.25F, 0.5F);
  const std::size_t before = held.client.Frames().size();
  Settle(held.loop);
  const TouchClient::Mouse* release = held.client.FirstRelease(before);
  ASSERT_NE(release, nullptr);
  EXPECT_TRUE(release->valid);
  EXPECT_FLOAT_EQ(release->position.x, At(0.25F, 0.5F).x);
  EXPECT_FALSE(held.client.LastFrame().valid);
}

TEST_F(TouchInputTest, ACancelledTouchReleasesTheMouseOutsideTheWindow) {
  if (!Open(Options())) {
    GTEST_SKIP() << skip_reason_;
  }
  TouchClient client(/*takes_touches=*/false);
  MainLoop loop = Loop(client);
  Push(SDL_EVENT_FINGER_DOWN, 1, 0.5F, 0.5F);
  Settle(loop);
  ASSERT_TRUE(client.LastFrame().down);
  Push(SDL_EVENT_FINGER_CANCELED, 1, 0.5F, 0.5F);
  const std::size_t before = client.Frames().size();
  Settle(loop);
  const TouchClient::Mouse* release = client.FirstRelease(before);
  ASSERT_NE(release, nullptr);
  EXPECT_FALSE(release->valid);  // where nothing can be clicked
}

}  // namespace
}  // namespace dsb::app_platform
