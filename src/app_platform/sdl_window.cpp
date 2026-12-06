#include "sdl_window.h"

#include <algorithm>
#include <cmath>

#include <SDL3/SDL_video.h>

#include "sdl_error.h"

namespace dsb::app_platform {
namespace {

// Share of the display's usable area the initial window may cover at most.
constexpr float kMaxDisplayShare = 0.9F;
// The smallest initial size, so that a bogus option still yields a usable window.
constexpr int kMinSize = 320;

int ScaledSize(int size, float content_scale, int usable) {
  const int scaled = static_cast<int>(std::lround(static_cast<float>(size) * content_scale));
  const int limit =
      usable > 0 ? static_cast<int>(static_cast<float>(usable) * kMaxDisplayShare) : scaled;
  return std::max(kMinSize, std::min(scaled, limit));
}

}  // namespace

void SdlWindowDeleter::operator()(SDL_Window* window) const noexcept {
  SDL_DestroyWindow(window);
}

Expected<SdlWindowPtr> CreateMainWindow(const WindowOptions& options, float content_scale) {
  SDL_Rect usable{};
  if (!SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &usable)) {
    usable = SDL_Rect{};  // unknown: only the scaled size counts
  }
  SDL_WindowFlags flags =
      SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY;
#ifdef __EMSCRIPTEN__
  // In the browser the page is the window: the canvas fills it and follows its size.
  flags |= SDL_WINDOW_FILL_DOCUMENT;
#endif
  SDL_Window* const window =
      SDL_CreateWindow(options.title.c_str(), ScaledSize(options.width, content_scale, usable.w),
                       ScaledSize(options.height, content_scale, usable.h), flags);
  if (window == nullptr) {
    return Unexpected(SdlError(ErrorCode::kUnsupported, "Could not create an OpenGL window"));
  }
  return SdlWindowPtr(window);
}

void ShowMainWindow(SDL_Window& window) {
  SDL_SetWindowPosition(&window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
  SDL_ShowWindow(&window);
}

}  // namespace dsb::app_platform
