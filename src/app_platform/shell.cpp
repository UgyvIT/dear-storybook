#include "shell.h"

#include <utility>

#include "dsb/base/log.h"

namespace dsb::app_platform {
namespace {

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

}  // namespace

Expected<void> OpenShell(Shell& shell, const WindowOptions& options) {
  Error error;
  if (!Take(SdlVideo::Start(), shell.video, error)) {
    return Unexpected(std::move(error));
  }
  if (auto requested = RequestGlAttributes(); !requested) {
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
    LogInfo("gui",
            "vsync is unavailable; fallback limit is 165 fps while scrolling, 60 fps otherwise");
  }
  if (!Take(ImGuiBackends::Create(*shell.window, *shell.gl_context->Get()), shell.imgui, error)) {
    return Unexpected(std::move(error));
  }
  return {};
}

}  // namespace dsb::app_platform
