#pragma once

#include <optional>
#include <vector>

#include <SDL3/SDL_opengl.h>

namespace dsb::app_platform::testing {

/// Reads OpenGL objects back from the current context, so that a test can check what really
/// reached the GPU. Resolved through SDL, like the shell's own OpenGL calls.
class GlReadback {
 public:
  /// The functions of the current context, or nothing when the driver lacks one of them.
  [[nodiscard]] static std::optional<GlReadback> Load();

  /// The RGBA8 pixels of mip level 0 of a 2D texture, row by row from the first row uploaded.
  [[nodiscard]] std::vector<unsigned char> TexturePixels(GLuint texture, int width,
                                                         int height) const;

  /// Whether `texture` names a live texture object.
  [[nodiscard]] bool IsTexture(GLuint texture) const;

 private:
  using BindTextureFn = void(APIENTRY*)(GLenum target, GLuint texture);
  using GetIntegervFn = void(APIENTRY*)(GLenum name, GLint* data);
  using GetTexImageFn = void(APIENTRY*)(GLenum target, GLint level, GLenum format, GLenum type,
                                        void* pixels);
  using IsTextureFn = GLboolean(APIENTRY*)(GLuint texture);
  using PixelStoreiFn = void(APIENTRY*)(GLenum name, GLint value);

  BindTextureFn bind_texture_ = nullptr;
  GetIntegervFn get_integerv_ = nullptr;
  GetTexImageFn get_tex_image_ = nullptr;
  IsTextureFn is_texture_ = nullptr;
  PixelStoreiFn pixel_storei_ = nullptr;
};

}  // namespace dsb::app_platform::testing
