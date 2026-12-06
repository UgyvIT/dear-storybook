// The single translation unit that compiles stb's PNG decoder and encoder. stb is a system
// include, so its own warnings do not reach the build.

#include "stb_config.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

namespace dsb {

void ClearStbFailureReason() noexcept {
  stbi__g_failure_reason = nullptr;
}

}  // namespace dsb
