#include "sdl_error.h"

#include <string>
#include <string_view>
#include <utility>

#include <SDL3/SDL_error.h>

namespace dsb::app_platform {

Error SdlError(ErrorCode code, std::string_view what) {
  std::string message(what);
  const char* const detail = SDL_GetError();
  if (detail != nullptr && *detail != '\0') {
    message += ": ";
    message += detail;
  }
  return Error{.code = code, .message = std::move(message)};
}

}  // namespace dsb::app_platform
