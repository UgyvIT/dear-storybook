// MainLoop::Refresh, the step the browser drives once per display refresh, run natively on SDL's
// offscreen video driver (no window appears on the desktop).

#include "main_loop.h"

#include <string>

#include <gtest/gtest.h>

#include <SDL3/SDL_hints.h>

#include "dsb/app_platform/platform_client.h"

#include "frame_pacer.h"
#include "shell.h"

namespace dsb::app_platform {
namespace {

// Counts frames; animates only when asked to.
class CountingClient final : public PlatformClient {
 public:
  explicit CountingClient(bool continuous) : continuous_(continuous) {}

  void Setup(float /*content_scale*/) override {}
  void Frame() override { ++frames_; }
  [[nodiscard]] bool WantsContinuousFrames() const override { return continuous_; }
  [[nodiscard]] int Frames() const { return frames_; }

 private:
  bool continuous_;
  int frames_ = 0;
};

class MainLoopRefreshTest : public ::testing::Test {
 protected:
  void SetUp() override {
    ASSERT_TRUE(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "offscreen", SDL_HINT_OVERRIDE));
  }

  // Opens the shell. False when it cannot: skip_reason_ says why, and anything but a machine
  // without an offscreen OpenGL context fails the test as well.
  bool Open(const WindowOptions& options) {
    options_ = options;
    const Expected<void> opened = OpenShell(shell_, options_);
    if (opened) {
      return true;
    }
    skip_reason_ = opened.error().ToString();
    if (opened.error().code != ErrorCode::kUnsupported) {
      ADD_FAILURE() << skip_reason_;
    }
    return false;
  }

  MainLoop Loop(PlatformClient& client) {
    return MainLoop(*shell_.window, client, options_, shell_.gl, shell_.vsync);
  }

  static WindowOptions Options(int quit_after_frames = 0) {
    return WindowOptions{.title = "dsb_app_platform_ui_tests",
                         .width = 320,
                         .height = 240,
                         .quit_after_frames = quit_after_frames};
  }

  std::string skip_reason_;

 private:
  WindowOptions options_;
  Shell shell_;
};

TEST_F(MainLoopRefreshTest, RendersOnEveryRefreshWhileTheClientAnimates) {
  if (!Open(Options())) {
    GTEST_SKIP() << skip_reason_;
  }
  CountingClient client(/*continuous=*/true);
  MainLoop loop = Loop(client);
  for (int refresh = 0; refresh < 5; ++refresh) {
    ASSERT_TRUE(loop.Refresh());
  }
  EXPECT_EQ(client.Frames(), 5);
  EXPECT_EQ(loop.Frames(), 5);
}

TEST_F(MainLoopRefreshTest, SkipsRefreshesWhileIdle) {
  if (!Open(Options())) {
    GTEST_SKIP() << skip_reason_;
  }
  CountingClient client(/*continuous=*/false);
  MainLoop loop = Loop(client);
  constexpr int kRefreshes = 50;
  for (int refresh = 0; refresh < kRefreshes; ++refresh) {
    ASSERT_TRUE(loop.Refresh());
  }
  // The frames that settle the layout, then one per idle heartbeat at most: far fewer than
  // refreshes, which come back to back here.
  EXPECT_GE(client.Frames(), FramePacer::kFramesAfterActivity);
  EXPECT_LT(client.Frames(), kRefreshes);
}

TEST_F(MainLoopRefreshTest, EndsAtTheFrameLimit) {
  if (!Open(Options(/*quit_after_frames=*/3))) {
    GTEST_SKIP() << skip_reason_;
  }
  CountingClient client(/*continuous=*/false);
  MainLoop loop = Loop(client);
  EXPECT_TRUE(loop.Refresh());
  EXPECT_TRUE(loop.Refresh());
  EXPECT_FALSE(loop.Refresh());
  EXPECT_FALSE(loop.Refresh());
  EXPECT_EQ(client.Frames(), 3);
}

}  // namespace
}  // namespace dsb::app_platform
