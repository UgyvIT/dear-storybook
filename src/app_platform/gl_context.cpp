#include "gl_context.h"

#include <SDL3/SDL_video.h>

#include "sdl_error.h"

namespace dsb::app_platform {

Expected<void> RequestGl32CoreAttributes() {
  const bool ok = SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG)
                  && SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE)
                  && SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3)
                  && SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2)
                  && SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1)
                  && SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24)
                  && SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
  if (!ok) {
    return Unexpected(SdlError(ErrorCode::kInternal, "Could not request an OpenGL 3.2 context"));
  }
  return {};
}

Expected<std::unique_ptr<GlContext>> GlContext::Create(SDL_Window& window) {
  SDL_GLContextState* const context = SDL_GL_CreateContext(&window);
  if (context == nullptr) {
    return Unexpected(
        SdlError(ErrorCode::kUnsupported, "Could not create an OpenGL 3.2 core profile context"));
  }
  auto owner = std::unique_ptr<GlContext>(new GlContext(context));
  if (!SDL_GL_MakeCurrent(&window, context)) {
    return Unexpected(SdlError(ErrorCode::kInternal, "Could not make the OpenGL context current"));
  }
  return owner;
}

GlContext::~GlContext() {
  SDL_GL_DestroyContext(context_);
}

bool GlContext::EnableVsync() {
  return SDL_GL_SetSwapInterval(1);
}

}  // namespace dsb::app_platform
