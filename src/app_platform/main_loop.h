#pragma once

#include <cstdint>

#include "dsb/app_platform/platform_client.h"
#include "dsb/app_platform/run_platform_app.h"

#include "frame_pacer.h"
#include "gl_functions.h"
#include "touch_fallback.h"

union SDL_Event;
struct SDL_Window;

namespace dsb::app_platform {

/// The shell's main loop: waits for or polls SDL events as the FramePacer decides, feeds them to
/// Dear ImGui (finger events to the client first), runs one client frame at a time and presents
/// it. Expects the window, the OpenGL context and the ImGui context with its backends to be set
/// up and current.
///
/// Run drives the loop itself, blocking until it ends. Where the display drives it instead (the
/// browser calls back once per refresh and must get control back in between), the caller calls
/// Refresh on each callback.
class MainLoop {
 public:
  /// All references must outlive the loop.
  MainLoop(SDL_Window& window, PlatformClient& client, const WindowOptions& options,
           const GlFunctions& gl, bool vsync) noexcept;

  /// Runs until the window is closed, the client asks to quit or the frame limit is reached;
  /// returns the number of frames rendered.
  int Run();

  /// One display refresh, without blocking: handles the events that arrived and renders a frame
  /// if the FramePacer says one is due. False once the loop has ended (as Run would return).
  [[nodiscard]] bool Refresh();

  /// Input arrived by another way than SDL's events (in the browser, from the page's on-screen
  /// keyboard): the next frames render as after an event.
  void Wake() noexcept { pacer_.OnActivity(); }

  /// Frames rendered so far.
  [[nodiscard]] int Frames() const noexcept { return frames_; }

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
  TouchMouse touch_mouse_;  ///< For the touches the client does not take.
  bool quit_requested_ = false;
  int frames_ = 0;
  std::uint64_t last_frame_start_ns_ = 0;  ///< SDL_GetTicksNS when Refresh last rendered.
};

}  // namespace dsb::app_platform
