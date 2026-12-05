#pragma once

#include <SDL3/SDL_opengl.h>

#include "dsb/base/expected.h"

namespace dsb::app_platform {

/// The few OpenGL calls the shell makes itself (Dear ImGui's backend loads its own), resolved
/// through SDL from the current context, so that nothing links an OpenGL library directly.
class GlFunctions {
 public:
  /// Resolves the functions from the current OpenGL context.
  [[nodiscard]] static Expected<GlFunctions> Load();

  /// Sets the viewport to the whole framebuffer and clears it to the given colour.
  void ClearFramebuffer(int width, int height, float red, float green, float blue) const;

 private:
  using ViewportFn = void(APIENTRY*)(GLint x, GLint y, GLsizei width, GLsizei height);
  using ClearColorFn = void(APIENTRY*)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
  using ClearFn = void(APIENTRY*)(GLbitfield mask);

  ViewportFn viewport_ = nullptr;
  ClearColorFn clear_color_ = nullptr;
  ClearFn clear_ = nullptr;
};

}  // namespace dsb::app_platform
