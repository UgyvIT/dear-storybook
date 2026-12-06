#pragma once

#include <cstdint>

namespace dsb::app_ui {

/// A finger on a touch screen, as a platform shell reports it (the SDL3 shell's TouchEvent; the
/// workbench does not depend on the shell).
struct TouchPoint {
  /// kCancel: the system took the touch away; whatever the finger started must not complete.
  enum class Phase : std::uint8_t { kDown, kMove, kUp, kCancel };
  Phase phase = Phase::kDown;
  std::int64_t finger = 0;  ///< The same from the finger's kDown to its kUp or kCancel.
  float x = 0.0F;           ///< In window coordinates, those of Dear ImGui's mouse.
  float y = 0.0F;
  double time = 0.0;  ///< Seconds, monotonic.
};

}  // namespace dsb::app_ui
