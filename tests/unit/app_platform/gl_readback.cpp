#include "gl_readback.h"

#include <cstddef>
#include <optional>
#include <vector>

#include <SDL3/SDL_video.h>

namespace dsb::app_platform::testing {
namespace {

template <class Function>
bool Resolve(const char* name, Function& function) {
  function = reinterpret_cast<Function>(SDL_GL_GetProcAddress(name));
  return function != nullptr;
}

}  // namespace

std::optional<GlReadback> GlReadback::Load() {
  GlReadback gl;
  if (!Resolve("glBindTexture", gl.bind_texture_) || !Resolve("glGetIntegerv", gl.get_integerv_)
      || !Resolve("glGetTexImage", gl.get_tex_image_) || !Resolve("glIsTexture", gl.is_texture_)
      || !Resolve("glPixelStorei", gl.pixel_storei_)) {
    return std::nullopt;
  }
  return gl;
}

std::vector<unsigned char> GlReadback::TexturePixels(GLuint texture, int width, int height) const {
  std::vector<unsigned char> pixels(static_cast<std::size_t>(width)
                                    * static_cast<std::size_t>(height) * 4U);
  GLint previous_texture = 0;
  GLint previous_alignment = 0;
  get_integerv_(GL_TEXTURE_BINDING_2D, &previous_texture);
  get_integerv_(GL_PACK_ALIGNMENT, &previous_alignment);
  bind_texture_(GL_TEXTURE_2D, texture);
  pixel_storei_(GL_PACK_ALIGNMENT, 1);
  get_tex_image_(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
  pixel_storei_(GL_PACK_ALIGNMENT, previous_alignment);
  bind_texture_(GL_TEXTURE_2D, static_cast<GLuint>(previous_texture));
  return pixels;
}

bool GlReadback::IsTexture(GLuint texture) const {
  return is_texture_(texture) == GL_TRUE;
}

}  // namespace dsb::app_platform::testing
