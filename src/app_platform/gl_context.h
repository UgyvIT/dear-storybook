#pragma once

#include <memory>

#include "dsb/base/expected.h"

struct SDL_Window;
struct SDL_GLContextState;

namespace dsb::app_platform {

#ifdef __EMSCRIPTEN__
/// The OpenGL the shell runs on: in the browser, WebGL 2, which is OpenGL ES 3.0.
inline constexpr const char* kGlName = "WebGL 2";
/// The GLSL version line for Dear ImGui's OpenGL 3 backend, matching kGlName.
inline constexpr const char* kGlslVersion = "#version 300 es";
#else
/// The OpenGL the shell runs on: OpenGL 3.2 core, the newest that every desktop offers.
inline constexpr const char* kGlName = "OpenGL 3.2 core profile";
/// The GLSL version line for Dear ImGui's OpenGL 3 backend, matching kGlName.
inline constexpr const char* kGlslVersion = "#version 150";
#endif

/// Requests a context of kGlName (on desktops forward compatible, as macOS requires) with a
/// double buffered framebuffer for the windows created afterwards: SDL picks the window's pixel
/// format at creation, so this must run before the window is created.
[[nodiscard]] Expected<void> RequestGlAttributes();

/// An OpenGL context for a window, current on this thread for the lifetime of the object.
class GlContext {
 public:
  /// Creates the context and makes it current. Fails with ErrorCode::kUnsupported when the
  /// driver offers no kGlName context.
  [[nodiscard]] static Expected<std::unique_ptr<GlContext>> Create(SDL_Window& window);

  GlContext(const GlContext&) = delete;
  GlContext& operator=(const GlContext&) = delete;
  GlContext(GlContext&&) = delete;
  GlContext& operator=(GlContext&&) = delete;
  ~GlContext();

  [[nodiscard]] SDL_GLContextState* Get() const noexcept { return context_; }

  /// Synchronizes buffer swaps with the display; false when the driver refuses (the offscreen
  /// driver, some virtual machines), in which case the caller has to pace frames itself.
  [[nodiscard]] static bool EnableVsync();

 private:
  explicit GlContext(SDL_GLContextState* context) noexcept : context_(context) {}

  SDL_GLContextState* context_;
};

}  // namespace dsb::app_platform
