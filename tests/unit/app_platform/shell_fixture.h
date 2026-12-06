#pragma once

#include <string>

#include <gtest/gtest.h>

#include <SDL3/SDL_hints.h>

#include "dsb/app_platform/platform_client.h"
#include "dsb/app_platform/run_platform_app.h"

#include "main_loop.h"
#include "shell.h"

namespace dsb::app_platform {

/// The shell on SDL's offscreen video driver (no window appears on the desktop), for tests of
/// what the main loop does with a client.
class OffscreenShellTest : public ::testing::Test {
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

  [[nodiscard]] SDL_Window& Window() const { return *shell_.window; }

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

}  // namespace dsb::app_platform
