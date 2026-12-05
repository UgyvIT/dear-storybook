#pragma once

#include "dsb/app_platform/platform_client.h"
#include "dsb/app_platform/run_platform_app.h"

#include "frame_pacer.h"
#include "gl_functions.h"

union SDL_Event;
struct SDL_Window;

namespace dsb::app_platform {

/// The shell's main loop: waits for or polls SDL events as the FramePacer decides, feeds them to
/// Dear ImGui, runs one client frame at a time and presents it. Expects the window, the OpenGL
/// context and the ImGui context with its backends to be set up and current.
class MainLoop {
 public:
  /// All references must outlive the loop.
  MainLoop(SDL_Window& window, PlatformClient& client, const WindowOptions& options,
           const GlFunctions& gl, bool vsync) noexcept;

  /// Runs until the window is closed, the client asks to quit or the frame limit is reached;
  /// returns the number of frames rendered.
  int Run();

 private:
  void WaitForEvents();
  void PollEvents();
  void HandleEvent(const SDL_Event& event);
  void RenderFrame();
  [[nodiscard]] bool Minimized() const;
  [[nodiscard]] bool Done() const;

  SDL_Window* window_;
  PlatformClient* client_;
  const WindowOptions* options_;
  const GlFunctions* gl_;
  FramePacer pacer_;
  bool quit_requested_ = false;
  int frames_ = 0;
};

}  // namespace dsb::app_platform
