#include "main_loop.h"

#include <chrono>
#include <cstdint>
#include <optional>

#include <imgui.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>
#include <imgui_impl_sdl3.h>

#include "imgui_backends.h"
#include "touch_input.h"

namespace dsb::app_platform {

MainLoop::MainLoop(SDL_Window& window, PlatformClient& client, const WindowOptions& options,
                   const GlFunctions& gl, bool vsync) noexcept
    : window_(&window), client_(&client), options_(&options), gl_(&gl), pacer_(vsync) {}

int MainLoop::Run() {
  while (!Done()) {
    WaitForEvents();
    PollEvents();
    if (quit_requested_) {
      break;
    }
    if (Minimized()) {
      // Nothing to show: sleep until the window comes back (or the next heartbeat).
      SDL_WaitEventTimeout(nullptr, static_cast<Sint32>(FramePacer::kIdleHeartbeat.count()));
      continue;
    }
    const std::uint64_t start = SDL_GetTicksNS();
    RenderFrame();
    const std::chrono::nanoseconds pause =
        pacer_.OnFrameRendered(std::chrono::nanoseconds(SDL_GetTicksNS() - start));
    if (pause > std::chrono::nanoseconds::zero()) {
      SDL_DelayNS(static_cast<Uint64>(pause.count()));
    }
  }
  return frames_;
}

bool MainLoop::Refresh() {
  PollEvents();
  if (Done()) {
    return false;
  }
  if (Minimized()) {
    return true;
  }
  const bool continuous = options_->quit_after_frames > 0 || client_->WantsContinuousFrames();
  const std::uint64_t start = SDL_GetTicksNS();
  if (frames_ > 0
      && !pacer_.FrameDue(continuous, std::chrono::nanoseconds(start - last_frame_start_ns_))) {
    return true;  // idle: the last frame stays on screen
  }
  last_frame_start_ns_ = start;
  RenderFrame();
  // The display paces the refreshes, so the pacer's pause does not apply.
  static_cast<void>(pacer_.OnFrameRendered(std::chrono::nanoseconds(SDL_GetTicksNS() - start)));
  return !Done();
}

void MainLoop::WaitForEvents() {
  const bool continuous = options_->quit_after_frames > 0 || client_->WantsContinuousFrames();
  const std::chrono::milliseconds wait = pacer_.EventWait(continuous);
  if (wait == std::chrono::milliseconds::zero()) {
    return;
  }
  SDL_Event event;
  if (SDL_WaitEventTimeout(&event, static_cast<Sint32>(wait.count()))) {
    HandleEvent(event);
  }
}

void MainLoop::PollEvents() {
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    HandleEvent(event);
  }
}

void MainLoop::HandleEvent(const SDL_Event& event) {
  if (event.type == SDL_EVENT_MOUSE_WHEEL
      || (event.type == SDL_EVENT_MOUSE_MOTION && (event.motion.state & SDL_BUTTON_LMASK) != 0)) {
    pacer_.OnScroll();
  } else {
    pacer_.OnActivity();
  }
  // Fingers go to the client, not to the SDL backend, which knows only mice.
  if (const std::optional<TouchEvent> touch = ToTouchEvent(event, *window_)) {
    if (!client_->Touch(*touch)) {
      touch_mouse_.Feed(*touch, ImGui::GetIO());
    }
    return;
  }
  ImGui_ImplSDL3_ProcessEvent(&event);
  switch (event.type) {
    case SDL_EVENT_QUIT:
      quit_requested_ = true;
      break;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      quit_requested_ = quit_requested_ || event.window.windowID == SDL_GetWindowID(window_);
      break;
    default:
      break;
  }
}

void MainLoop::RenderFrame() {
  ImGuiBackends::NewFrame();
  client_->Frame();
  // Visible only where the client leaves the window uncovered, e.g. while resizing.
  const ImVec4 background = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
  int width = 0;
  int height = 0;
  SDL_GetWindowSizeInPixels(window_, &width, &height);
  gl_->ClearFramebuffer(width, height, background.x, background.y, background.z);
  ImGuiBackends::Render();
  SDL_GL_SwapWindow(window_);
  ++frames_;
}

bool MainLoop::Minimized() const {
  return (SDL_GetWindowFlags(window_) & SDL_WINDOW_MINIMIZED) != 0;
}

bool MainLoop::Done() const {
  const bool frame_limit_reached =
      options_->quit_after_frames > 0 && frames_ >= options_->quit_after_frames;
  return quit_requested_ || frame_limit_reached || client_->WantsToQuit();
}

}  // namespace dsb::app_platform
