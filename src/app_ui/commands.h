#pragma once

// The workbench's actions as data. The toolbar, the command palette, the shortcut overlay and
// the keyboard all reach an action through one Command, so its title, shortcut and enabled
// state can never disagree between them.

#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

namespace dsb::app_ui {

/// The id of the command that opens and closes the command palette.
inline constexpr std::string_view kCommandPaletteId = "workbench.command-palette";
/// The id of the command that switches the workbench between its dark and light theme.
inline constexpr std::string_view kToggleThemeId = "workbench.toggle-theme";

/// One action of the workbench.
struct Command {
  std::string id{};     ///< Stable and dotted, such as "canvas.zoom-in": what tests and code use.
  std::string title{};  ///< Sentence case, as the palette lists it: "Zoom in".
  char32_t icon = 0;    ///< A Lucide code point (dsb/assets/icons_lucide.h); 0 for none.
  /// The chord that runs the command (see shortcuts.h); ImGuiKey_None for none.
  ImGuiKeyChord shortcut = ImGuiKey_None;
  /// A second chord for the same action, such as Ctrl+F beside "/"; menus show only the first.
  ImGuiKeyChord alternate_shortcut = ImGuiKey_None;
  /// Runs again while the chord is held, for stepping actions such as zooming.
  bool repeat = false;
  /// Whether the command can run now; empty means always. Called every frame for visible
  /// commands, so it must be cheap and must not change any state.
  std::function<bool()> enabled{};
  std::function<void()> run{};  ///< Required.
};

/// The commands of the workbench, in registration order.
class CommandRegistry {
 public:
  /// Registers `command`. A duplicate or empty id, or a missing `run`, is a programming error
  /// in the workbench's own setup, so it throws std::logic_error instead of returning an error.
  void Add(Command command);

  /// The command with this id, or null. Valid until the next Add.
  [[nodiscard]] const Command* Find(std::string_view id) const;

  /// Whether `command` can run now.
  [[nodiscard]] static bool IsEnabled(const Command& command);

  /// Runs the command with this id. Returns false, without running anything, when the id is
  /// unknown or the command is disabled; buttons may ignore that, so it is not [[nodiscard]],
  /// and not const either, since running is the one thing that acts through the registry.
  bool Run(std::string_view id);

  /// Every command in registration order, the order the palette lists them in.
  [[nodiscard]] std::span<const Command> All() const noexcept { return commands_; }

 private:
  std::vector<Command> commands_;
};

}  // namespace dsb::app_ui
