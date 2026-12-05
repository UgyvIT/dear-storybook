#pragma once

#include <memory>

#include "dsb/base/expected.h"

struct SDL_Window;
struct SDL_GLContextState;

namespace dsb::app_platform {

/// The GLSL version line for Dear ImGui's OpenGL 3 backend, matching OpenGL 3.2 core.
inline constexpr const char* kGlslVersion = "#version 150";

/// Requests an OpenGL 3.2 core profile (forward compatible, as macOS requires) with a double
/// buffered framebuffer for the windows created afterwards: SDL picks the window's pixel format
/// at creation, so this must run before the window is created.
[[nodiscard]] Expected<void> RequestGl32CoreAttributes();

/// An OpenGL context for a window, current on this thread for the lifetime of the object.
class GlContext {
 public:
  /// Creates the context and makes it current. Fails with ErrorCode::kUnsupported when the
  /// driver offers no OpenGL 3.2 core profile.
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
