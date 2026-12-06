#pragma once

// The workbench's keyboard shortcuts (section 5.4 of the design): the default chords, their
// display text, and the per-frame dispatch that runs the matching command.

#include <array>
#include <string>

#include <imgui.h>

#include "commands.h"

namespace dsb::app_ui {

/// The default chords, one per row of the design's shortcut table. Panels and command
/// registrations name these instead of spelling keys, so the palette, the F1 overlay and the
/// key hints show exactly the chords that fire. ImGuiMod_Ctrl is Cmd on macOS.
namespace shortcut {

/// `key` with Ctrl held. Chords are plain ints in ImGui, hence the casts.
[[nodiscard]] constexpr ImGuiKeyChord Ctrl(ImGuiKey key) noexcept {
  return static_cast<ImGuiKeyChord>(static_cast<unsigned>(ImGuiMod_Ctrl)
                                    | static_cast<unsigned>(key));
}

/// `key` with Ctrl and Shift held.
[[nodiscard]] constexpr ImGuiKeyChord CtrlShift(ImGuiKey key) noexcept {
  return static_cast<ImGuiKeyChord>(static_cast<unsigned>(Ctrl(key))
                                    | static_cast<unsigned>(ImGuiMod_Shift));
}

/// `key` with Alt held.
[[nodiscard]] constexpr ImGuiKeyChord Alt(ImGuiKey key) noexcept {
  return static_cast<ImGuiKeyChord>(static_cast<unsigned>(ImGuiMod_Alt)
                                    | static_cast<unsigned>(key));
}

inline constexpr ImGuiKeyChord kFocusSearch = ImGuiKey_Slash;
inline constexpr ImGuiKeyChord kFocusSearchAlternate = Ctrl(ImGuiKey_F);

/// Inside the sidebar tree, handled by the tree itself rather than by commands.
inline constexpr ImGuiKeyChord kTreeUp = ImGuiKey_UpArrow;
inline constexpr ImGuiKeyChord kTreeDown = ImGuiKey_DownArrow;
inline constexpr ImGuiKeyChord kTreeCollapse = ImGuiKey_LeftArrow;
inline constexpr ImGuiKeyChord kTreeExpand = ImGuiKey_RightArrow;
inline constexpr ImGuiKeyChord kTreeOpen = ImGuiKey_Enter;

inline constexpr ImGuiKeyChord kPreviousStory = Alt(ImGuiKey_UpArrow);
inline constexpr ImGuiKeyChord kNextStory = Alt(ImGuiKey_DownArrow);

inline constexpr ImGuiKeyChord kCommandPalette = Ctrl(ImGuiKey_K);

inline constexpr ImGuiKeyChord kZoomIn = Ctrl(ImGuiKey_Equal);
inline constexpr ImGuiKeyChord kZoomOut = Ctrl(ImGuiKey_Minus);
inline constexpr ImGuiKeyChord kZoomActualSize = Ctrl(ImGuiKey_0);
inline constexpr ImGuiKeyChord kZoomFit = Ctrl(ImGuiKey_9);

inline constexpr ImGuiKeyChord kToggleGrid = ImGuiKey_G;
inline constexpr ImGuiKeyChord kToggleRulers = ImGuiKey_R;
inline constexpr ImGuiKeyChord kCycleTheme = ImGuiKey_T;
inline constexpr ImGuiKeyChord kCycleDensity = ImGuiKey_D;

inline constexpr ImGuiKeyChord kResetArgs = Ctrl(ImGuiKey_R);
inline constexpr ImGuiKeyChord kRestartStory = ImGuiKey_F5;

inline constexpr ImGuiKeyChord kCopyCode = CtrlShift(ImGuiKey_C);
inline constexpr ImGuiKeyChord kCopyLink = Ctrl(ImGuiKey_L);

/// The centre tabs (Canvas, Docs, Code) and the right tabs (Controls, Actions, Logs), in order.
inline constexpr std::array<ImGuiKeyChord, 3> kCentreTabs{ImGuiKey_1, ImGuiKey_2, ImGuiKey_3};
inline constexpr std::array<ImGuiKeyChord, 3> kRightTabs{Alt(ImGuiKey_1), Alt(ImGuiKey_2),
                                                         Alt(ImGuiKey_3)};

inline constexpr ImGuiKeyChord kShortcutOverlay = ImGuiKey_F1;

/// The interface's size: Ctrl+Shift with the keys that zoom the canvas.
inline constexpr ImGuiKeyChord kLargerInterface = CtrlShift(ImGuiKey_Equal);
inline constexpr ImGuiKeyChord kSmallerInterface = CtrlShift(ImGuiKey_Minus);
inline constexpr ImGuiKeyChord kResetInterface = CtrlShift(ImGuiKey_0);

/// Releases the canvas's hold on the keyboard and closes popups; handled where those live.
inline constexpr ImGuiKeyChord kReleaseInput = ImGuiKey_Escape;

}  // namespace shortcut

/// The chord as the workbench shows it: "Ctrl+Shift+C", "F1", "/", "Alt+Down", "Ctrl+=".
/// Empty for ImGuiKey_None. With ImGui's Mac behaviour (io.ConfigMacOSXBehaviors), which swaps
/// the keys, Ctrl reads "Cmd" and Super reads "Ctrl". Needs no ImGui context; without one it
/// names the keys as elsewhere.
[[nodiscard]] std::string FormatChord(ImGuiKeyChord chord);

/// Whether pressing `chord` in a text field would type or edit text: no Ctrl, Alt or Super,
/// on a key that produces a character or moves the text cursor. Such chords must stay quiet
/// while the user types, or searching for "grid" would toggle the grid.
[[nodiscard]] bool ConflictsWithTyping(ImGuiKeyChord chord) noexcept;

/// Runs the enabled command whose shortcut was pressed this frame, at most one, and returns
/// its id; empty when none ran. Call it once per frame between NewFrame and Render, outside
/// any disabled block: ImGui routes a shortcut only to callers that asked for it in the
/// previous frame too. Chords that ConflictsWithTyping are skipped while a text field is
/// being edited. While the canvas forwards the keyboard to the story
/// (AppState::canvas_has_input) do not call it at all: every key belongs to the story then.
std::string DispatchShortcuts(CommandRegistry& registry);

}  // namespace dsb::app_ui
