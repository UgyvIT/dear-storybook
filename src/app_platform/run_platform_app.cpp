#include "dsb/app_platform/run_platform_app.h"

#include <memory>
#include <utility>

#include "dsb/base/log.h"

#include "gl_context.h"
#include "gl_functions.h"
#include "imgui_backends.h"
#include "main_loop.h"
#include "sdl_video.h"
#include "sdl_window.h"

namespace dsb::app_platform {
namespace {

// Everything the main loop runs on, in construction order; members are destroyed in reverse,
// which is the order SDL, OpenGL and Dear ImGui require, also after a partial failure.
struct Shell {
  std::unique_ptr<SdlVideo> video;
  float content_scale = 1.0F;
  SdlWindowPtr window;
  std::unique_ptr<GlContext> gl_context;
  GlFunctions gl;
  bool vsync = false;
  std::unique_ptr<ImGuiBackends> imgui;
};

// Assigns the value of `result` to `target`, or returns false and moves its error to `error`.
template <class T, class U>
bool Take(Expected<T> result, U& target, Error& error) {
  if (!result) {
    error = std::move(result).error();
    return false;
  }
  target = std::move(result).value();
  return true;
}

Expected<void> OpenShell(Shell& shell, const WindowOptions& options) {
  Error error;
  if (!Take(SdlVideo::Start(), shell.video, error)) {
    return Unexpected(std::move(error));
  }
  if (auto requested = RequestGl32CoreAttributes(); !requested) {
    return Unexpected(std::move(requested).error());
  }
  shell.content_scale = SdlVideo::PrimaryDisplayContentScale();
  if (!Take(CreateMainWindow(options, shell.content_scale), shell.window, error)
      || !Take(GlContext::Create(*shell.window), shell.gl_context, error)
      || !Take(GlFunctions::Load(), shell.gl, error)) {
    return Unexpected(std::move(error));
  }
  shell.vsync = GlContext::EnableVsync();
  if (!shell.vsync) {
    LogInfo("gui", "vsync is unavailable; frames are capped at 60 per second instead");
  }
  if (!Take(ImGuiBackends::Create(*shell.window, *shell.gl_context->Get()), shell.imgui, error)) {
    return Unexpected(std::move(error));
  }
  return {};
}

}  // namespace

Expected<int> RunPlatformApp(PlatformClient& client, const WindowOptions& options) {
  Shell shell;
  if (auto opened = OpenShell(shell, options); !opened) {
    return Unexpected(std::move(opened).error());
  }
  client.Setup(shell.content_scale);
  ShowMainWindow(*shell.window);
  MainLoop loop(*shell.window, client, options, shell.gl, shell.vsync);
  const int frames = loop.Run();
  client.Shutdown();
  LogDebug("gui", "main loop ended after {} frames", frames);
  return 0;
}

}  // namespace dsb::app_platform
