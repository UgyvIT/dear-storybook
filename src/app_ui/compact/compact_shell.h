#pragma once

#include <array>
#include <span>
#include <string_view>

#include "app_context.h"
#include "compact/bottom_sheet.h"
#include "compact/mode_sheet.h"
#include "panel.h"

namespace dsb::app_ui {

/// The workbench on a narrow window (LayoutClass::kCompact): one panel at a time, filling the
/// space between a top bar and a bottom bar that picks it. The bottom bar holds four panels and
/// "More", which opens a sheet with the others; the top bar names the story (tapped, it shows
/// the story list) and opens the mode sheet. The panel shown is AppState::compact_view; a story
/// picked in the story list opens on the canvas.
class CompactShell {
 public:
  /// The panels: `bar` in the bottom bar, in order, then `more` behind "More". They outlive
  /// the shell.
  CompactShell(std::array<Panel*, 4> bar, std::span<Panel* const> more) : bar_(bar), more_(more) {}

  /// The top bar's contents, in the toolbar's window.
  void DrawTopBar(const AppContext& app);
  /// The view from `top` down, the bottom bar and the open sheet.
  void Draw(AppContext& app, float top);
  /// A sheet is open and answers the keyboard.
  [[nodiscard]] bool SheetOpen() const noexcept { return sheet_.IsOpen() || mode_.IsOpen(); }

  /// The panel the compact layout shows for `view` (a panel's Id); the canvas, or the first bar
  /// panel, when no panel has that id.
  [[nodiscard]] Panel& Shown(std::string_view view) const;

 private:
  void DrawBar(AppContext& app);
  void DrawMoreSheet(AppContext& app);

  std::array<Panel*, 4> bar_;
  std::span<Panel* const> more_;
  BottomSheet sheet_;  ///< More.
  ModeSheet mode_;
};

}  // namespace dsb::app_ui
