#pragma once

#include <memory>
#include <string>

#include "dsb/app_platform/platform_client.h"
#include "dsb/base/expected.h"

namespace dsb::app_platform {

/// How the platform shell opens its window and how long it runs.
struct WindowOptions {
  /// Window title, UTF-8.
  std::string title = "DearStorybook";
  /// Initial size of the window's client area at a content scale of 1. The shell multiplies it
  /// by the display's content scale and keeps it within the display's usable area.
  int width = 1440;
  int height = 900;
  /// Ends the loop after this many frames, for smoke tests; 0 runs until the window is closed.
  /// While counting, the shell renders continuously instead of waiting for input.
  int quit_after_frames = 0;
};

/// Opens an SDL3 window with an OpenGL 3.2 core profile context (GLSL 150; in the browser WebGL
/// 2, GLSL ES 3.00) and vsync, creates a Dear ImGui context with docking enabled (no
/// multi-viewports, no imgui.ini: the application persists its layout itself), and runs
/// `client` until the window is closed, the client asks to quit, or `quit_after_frames` frames
/// were rendered. The ImGui context that was current before is current again afterwards.
///
/// Returns the process exit code, or why the shell could not start: ErrorCode::kUnsupported
/// when this machine offers no usable video device or OpenGL context (no display, headless CI
/// without EGL, a browser without WebGL 2), ErrorCode::kInternal for anything else.
///
/// In the browser (Emscripten) a page has to give control back between frames, so the loop
/// cannot run inside this call: it opens the window, starts a loop that the browser calls once
/// per display refresh, and returns 0 at once. `client` must then outlive the page, so pass it
/// to the overload that owns it.
[[nodiscard]] Expected<int> RunPlatformApp(PlatformClient& client, const WindowOptions& options);

/// RunPlatformApp for a client that it owns and destroys once the loop has ended and the shell
/// is closed: before returning, natively; in the browser, when the loop ends, which is usually
/// never (the page is closed instead).
[[nodiscard]] Expected<int> RunPlatformApp(std::unique_ptr<PlatformClient> client,
                                           const WindowOptions& options);

}  // namespace dsb::app_platform
