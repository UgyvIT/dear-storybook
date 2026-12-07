#pragma once

#include <optional>

#include "dsb/app_platform/platform_client.h"

union SDL_Event;
struct SDL_Window;

namespace dsb::app_platform {

/// Asks SDL to report touches as touches only, and a pen as a mouse only. By default it also
/// makes a mouse of the first finger (and on some platforms fingers of the mouse), and fingers
/// of a pen, so that a touch or a pen would reach the client twice. Before SDL_Init.
void ReportTouchesAsTouchesOnly();

/// `event` as the client sees it when it is a finger event on `window`, in its coordinates
/// (SDL's are fractions of the window's size); nullopt for every other event, a finger on no
/// window (a trackpad's) included.
[[nodiscard]] std::optional<TouchEvent> ToTouchEvent(const SDL_Event& event, SDL_Window& window);

}  // namespace dsb::app_platform
