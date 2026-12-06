#pragma once

#include <memory>

#include "dsb/app_platform/run_platform_app.h"
#include "dsb/base/expected.h"

#include "gl_context.h"
#include "gl_functions.h"
#include "imgui_backends.h"
#include "sdl_video.h"
#include "sdl_window.h"

namespace dsb::app_platform {

/// Everything the main loop runs on, in construction order; members are destroyed in reverse,
/// which is the order SDL, OpenGL and Dear ImGui require, also after a partial failure.
struct Shell {
  std::unique_ptr<SdlVideo> video;
  float content_scale = 1.0F;
  SdlWindowPtr window;
  std::unique_ptr<GlContext> gl_context;
  GlFunctions gl;
  bool vsync = false;
  std::unique_ptr<ImGuiBackends> imgui;
};

/// Starts SDL video, creates the (still hidden) window with its OpenGL context, turns on vsync
/// where the driver allows, and creates the Dear ImGui context with its backends, current from
/// now on. On failure, `shell` holds what was opened before the step that failed.
[[nodiscard]] Expected<void> OpenShell(Shell& shell, const WindowOptions& options);

}  // namespace dsb::app_platform
