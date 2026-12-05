#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "app_context.h"
#include "overlays/overlay_window.h"
#include "palette_model.h"
#include "shortcuts.h"

namespace dsb::app_ui {

/// The Ctrl+K palette: one field searching the commands that can run and every story, best
/// match first. Up and Down move, Enter or a click runs a command or opens a story; Escape,
/// Ctrl+K or a click beside it closes it.
class CommandPalette {
 public:
  /// Opens the palette on the next Draw, or closes it when it is open.
  void Toggle() noexcept { gate_.Toggle(); }

  /// Whether the palette has the keyboard; the workbench's shortcuts stay off meanwhile.
  [[nodiscard]] bool HasKeyboard() const noexcept { return gate_.HasKeyboard(); }

  /// Draws the palette while it is open and runs what was chosen. Once a frame, outside any
  /// window.
  void Draw(const AppContext& app);

 private:
  void Start(const AppContext& app);
  [[nodiscard]] std::optional<std::size_t> DrawContents(const Tokens& tokens);
  [[nodiscard]] bool DrawField(const Tokens& tokens, int& step);
  [[nodiscard]] std::optional<std::size_t> DrawRows(const Tokens& tokens);
  void Move(int step);
  static void Run(const AppContext& app, const PaletteItem& item);

  OverlayGate gate_{shortcut::kCommandPalette};
  bool focus_field_ = false;
  bool reveal_selected_ = false;
  std::string query_{};
  std::string ranked_query_{};  ///< The query `rows_` were ranked for.
  std::vector<PaletteItem> items_{};
  std::vector<PaletteRow> rows_{};
  int selected_ = 0;  ///< An index into `rows_`.
};

}  // namespace dsb::app_ui
