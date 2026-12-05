#include "gl_functions.h"

#include <SDL3/SDL_video.h>

#include "sdl_error.h"

namespace dsb::app_platform {
namespace {

template <class Function>
bool Resolve(const char* name, Function& function) {
  function = reinterpret_cast<Function>(SDL_GL_GetProcAddress(name));
  return function != nullptr;
}

}  // namespace

Expected<GlFunctions> GlFunctions::Load() {
  GlFunctions gl;
  if (!Resolve("glViewport", gl.viewport_) || !Resolve("glClearColor", gl.clear_color_)
      || !Resolve("glClear", gl.clear_)) {
    return Unexpected(SdlError(ErrorCode::kUnsupported,
                               "The OpenGL driver lacks glViewport, glClearColor or glClear"));
  }
  return gl;
}

void GlFunctions::ClearFramebuffer(int width, int height, float red, float green,
                                   float blue) const {
  viewport_(0, 0, width, height);
  clear_color_(red, green, blue, 1.0F);
  clear_(GL_COLOR_BUFFER_BIT);
}

}  // namespace dsb::app_platform
