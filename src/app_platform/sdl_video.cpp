#include "sdl_video.h"

#include <memory>

#include <SDL3/SDL_init.h>
#include <SDL3/SDL_video.h>

#include "sdl_error.h"
#include "text_locale.h"
#include "touch_input.h"

namespace dsb::app_platform {

Expected<std::unique_ptr<SdlVideo>> SdlVideo::Start() {
  ReportTouchesAsTouchesOnly();  // the main loop hands fingers to the client
  // A title stays readable without it, only not on every window manager: no reason to stop.
  (void)UseUtf8TextLocale();
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    return Unexpected(SdlError(ErrorCode::kUnsupported, "Could not start SDL video"));
  }
  return std::unique_ptr<SdlVideo>(new SdlVideo());
}

SdlVideo::~SdlVideo() {
  SDL_Quit();
}

float SdlVideo::PrimaryDisplayContentScale() {
  const float scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
  return scale > 0.0F ? scale : 1.0F;
}

}  // namespace dsb::app_platform
