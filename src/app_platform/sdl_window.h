#pragma once

#include <memory>

#include "dsb/app_platform/run_platform_app.h"
#include "dsb/base/expected.h"

struct SDL_Window;

namespace dsb::app_platform {

/// Destroys an SDL window.
struct SdlWindowDeleter {
  void operator()(SDL_Window* window) const noexcept;
};

/// An SDL window, owned.
using SdlWindowPtr = std::unique_ptr<SDL_Window, SdlWindowDeleter>;

/// Creates the hidden, resizable main window for OpenGL, high pixel density aware, sized by
/// `options` times `content_scale` and kept within the primary display's usable area. It is
/// hidden so that it appears only once something can be drawn (ShowMainWindow).
[[nodiscard]] Expected<SdlWindowPtr> CreateMainWindow(const WindowOptions& options,
                                                      float content_scale);

/// Centers the main window on its display and shows it.
void ShowMainWindow(SDL_Window& window);

}  // namespace dsb::app_platform
