#include "touch_input.h"

#include <algorithm>
#include <cstdint>
#include <optional>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_video.h>

namespace dsb::app_platform {
namespace {

constexpr double kNanosecondsPerSecond = 1e9;

std::optional<TouchEvent::Phase> PhaseOf(Uint32 type) {
  switch (type) {
    case SDL_EVENT_FINGER_DOWN:
      return TouchEvent::Phase::kDown;
    case SDL_EVENT_FINGER_MOTION:
      return TouchEvent::Phase::kMove;
    case SDL_EVENT_FINGER_UP:
      return TouchEvent::Phase::kUp;
    case SDL_EVENT_FINGER_CANCELED:
      return TouchEvent::Phase::kCancel;
    default:
      return std::nullopt;
  }
}

// A fraction of the window's `size` as a coordinate inside it, as SDL places the mouse it makes
// of a finger.
float Inside(float fraction, int size) {
  return std::clamp(fraction * static_cast<float>(size), 0.0F,
                    static_cast<float>(std::max(size - 1, 0)));
}

}  // namespace

void ReportTouchesAsTouchesOnly() {
  SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
  SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
  SDL_SetHint(SDL_HINT_PEN_TOUCH_EVENTS, "0");  // a pen is a mouse, as SDL also makes it
}

std::optional<TouchEvent> ToTouchEvent(const SDL_Event& event, SDL_Window& window) {
  const std::optional<TouchEvent::Phase> phase = PhaseOf(event.type);
  // A device with no place on the screen, such as a macOS trackpad, touches no window: its
  // fingers are where the pad is touched, and the pointer they move arrives as a mouse.
  if (!phase || event.tfinger.windowID != SDL_GetWindowID(&window)) {
    return std::nullopt;
  }
  int width = 0;
  int height = 0;
  SDL_GetWindowSize(&window, &width, &height);
  const SDL_TouchFingerEvent& finger = event.tfinger;
  return TouchEvent{.phase = *phase,
                    .finger = static_cast<std::int64_t>(finger.fingerID),
                    .x = Inside(finger.x, width),
                    .y = Inside(finger.y, height),
                    .time = static_cast<double>(finger.timestamp) / kNanosecondsPerSecond};
}

}  // namespace dsb::app_platform
