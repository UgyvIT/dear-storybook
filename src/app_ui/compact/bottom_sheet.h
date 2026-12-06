#pragma once

#include "overlays/overlay_window.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// A modal panel that rises from the bottom edge over the dimmed workbench: full width, as tall
/// as its contents up to 70 % of the window, past which it scrolls without a scrollbar, as the
/// compact views do; with rounded top corners. Tapping beside it or Escape closes it.
///
///     if (sheet_.Begin(tokens, "##more")) { DrawRows(); sheet_.End(closing ||
///     sheet_.ShouldClose()); }
class BottomSheet {
 public:
  void Open() noexcept { gate_.Toggle(); }
  [[nodiscard]] bool IsOpen() const noexcept { return gate_.HasKeyboard(); }

  /// Begins the sheet's window while it is open, its contents `inset` unscaled pixels in from
  /// the sides; false: draw nothing and do not call End.
  [[nodiscard]] bool Begin(const Tokens& tokens, const char* id, float inset = 0.0F);
  /// Whether it should close: Escape, or a tap beside it.
  [[nodiscard]] bool ShouldClose() const { return gate_.ShouldClose(); }
  /// Closes it when `close`, and ends its window.
  void End(bool close) { gate_.End(close); }

 private:
  OverlayGate gate_;
};

}  // namespace dsb::app_ui
