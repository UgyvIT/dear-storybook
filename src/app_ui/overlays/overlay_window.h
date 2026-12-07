#pragma once

// What the workbench's overlays (the command palette, the shortcut sheet) share: a modal
// window centred over the workbench, raised above it, that closes when clicked beside.

#include <cstdint>

#include <imgui.h>

#include "imgui_flags.h"
#include "theme/tokens.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {

/// Modal, undecorated and sized by its contents, as overlays are.
inline constexpr ImGuiWindowFlags kOverlayFlags =
    CombineFlags(ImGuiWindowFlags_NoTitleBar, ImGuiWindowFlags_NoResize, ImGuiWindowFlags_NoMove,
                 ImGuiWindowFlags_NoSavedSettings, ImGuiWindowFlags_AlwaysAutoResize);

/// The lowest screen y an overlay reaches: the workbench's bottom edge less a margin.
[[nodiscard]] float OverlayBottom(const Tokens& tokens);

/// Places the next window `width` unscaled pixels wide (less on a narrow window), centred
/// across the workbench and `top` (a fraction of its height) down from its top, and ending no
/// lower than OverlayBottom: a taller one scrolls.
void PlaceOverlay(const Tokens& tokens, float width, float top);

/// The overlay window's look while it lives: the raised surface, a strong border, the panel
/// radius and no padding, so its parts can run to its edges.
class OverlayLook {
 public:
  explicit OverlayLook(const Tokens& tokens);

 private:
  ColorScope colors_;
  StyleScope rounding_;
  StyleScope border_;
  StyleScope padding_;
};

/// A full-width hairline between an overlay's parts, as a layout item.
void OverlayDivider(const Tokens& tokens);

/// Whether the left button was clicked outside the current window this frame.
[[nodiscard]] bool ClickedOutsideWindow();

/// When an overlay opens and closes. Toggle asks; the overlay's Draw then calls Begin and, when
/// it returns true, End:
///
///     if (gate_.Opening()) { Reset(); }
///     if (gate_.Begin(id)) { DrawContents(); gate_.End(gate_.ShouldClose()); }
class OverlayGate {
 public:
  /// `chord` is the shortcut that opens the overlay and also closes it; 0 for none.
  explicit OverlayGate(ImGuiKeyChord chord = 0) noexcept : chord_(chord) {}

  /// Opens the overlay on the next Draw, or closes it when it is open.
  void Toggle() noexcept;

  /// Whether the overlay has the keyboard: open, or opening on the next Draw. The workbench's
  /// shortcuts stay off meanwhile, since an overlay answers its own keys.
  [[nodiscard]] bool HasKeyboard() const noexcept { return open_ || request_ == Request::kOpen; }

  /// Whether this Draw opens the overlay: the time to reset what it shows. Before Begin.
  [[nodiscard]] bool Opening() const noexcept { return request_ == Request::kOpen; }

  /// Opens the modal window `id` when asked to, and begins it while it is open, with
  /// kOverlayFlags and `flags`. False: draw nothing and do not call End.
  [[nodiscard]] bool Begin(const char* id, ImGuiWindowFlags flags = 0);

  /// Whether the overlay should close this frame: Toggle asked, Escape or the overlay's chord
  /// was pressed, or the mouse clicked beside it (except the click that opened it).
  [[nodiscard]] bool ShouldClose() const;

  /// Closes the overlay when `close`, and ends its window.
  void End(bool close);

 private:
  enum class Request : std::uint8_t { kNone, kOpen, kClose };

  ImGuiKeyChord chord_;
  Request request_ = Request::kNone;
  bool open_ = false;
  bool opened_now_ = false;
  bool close_asked_ = false;
};

}  // namespace dsb::app_ui
