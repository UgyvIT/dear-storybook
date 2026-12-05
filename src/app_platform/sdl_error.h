#pragma once

#include <string_view>

#include "dsb/base/error.h"

namespace dsb::app_platform {

/// An Error for an SDL call that failed: "<what>: <SDL_GetError()>".
[[nodiscard]] Error SdlError(ErrorCode code, std::string_view what);

}  // namespace dsb::app_platform
