#include "shortcuts.h"

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <utility>

namespace dsb::app_ui {
namespace {

using NamedKey = std::pair<ImGuiKey, std::string_view>;

// Short names for the keys whose ImGui names are long ("DownArrow") or spelled out ("Slash").
constexpr std::array<NamedKey, 34> kKeyNames{{
    {ImGuiKey_Tab, "Tab"},
    {ImGuiKey_LeftArrow, "Left"},
    {ImGuiKey_RightArrow, "Right"},
    {ImGuiKey_UpArrow, "Up"},
    {ImGuiKey_DownArrow, "Down"},
    {ImGuiKey_PageUp, "PgUp"},
    {ImGuiKey_PageDown, "PgDn"},
    {ImGuiKey_Home, "Home"},
    {ImGuiKey_End, "End"},
    {ImGuiKey_Insert, "Ins"},
    {ImGuiKey_Delete, "Del"},
    {ImGuiKey_Backspace, "Backspace"},
    {ImGuiKey_Space, "Space"},
    {ImGuiKey_Enter, "Enter"},
    {ImGuiKey_Escape, "Esc"},
    {ImGuiKey_Apostrophe, "'"},
    {ImGuiKey_Comma, ","},
    {ImGuiKey_Minus, "-"},
    {ImGuiKey_Period, "."},
    {ImGuiKey_Slash, "/"},
    {ImGuiKey_Semicolon, ";"},
    {ImGuiKey_Equal, "="},
    {ImGuiKey_LeftBracket, "["},
    {ImGuiKey_Backslash, "\\"},
    {ImGuiKey_RightBracket, "]"},
    {ImGuiKey_GraveAccent, "`"},
    {ImGuiKey_KeypadDecimal, "Num."},
    {ImGuiKey_KeypadDivide, "Num/"},
    {ImGuiKey_KeypadMultiply, "Num*"},
    {ImGuiKey_KeypadSubtract, "Num-"},
    {ImGuiKey_KeypadAdd, "Num+"},
    {ImGuiKey_KeypadEnter, "NumEnter"},
    {ImGuiKey_KeypadEqual, "Num="},
    {ImGuiKey_Menu, "Menu"},
}};

constexpr std::array<NamedKey, 4> kModifierNames{{
    {ImGuiMod_Ctrl, "Ctrl"},
    {ImGuiMod_Shift, "Shift"},
    {ImGuiMod_Alt, "Alt"},
    {ImGuiMod_Super, "Super"},
}};

constexpr unsigned kModMask = static_cast<unsigned>(ImGuiMod_Mask_);

// Modifiers that turn a key press into a command for a text field instead of text.
constexpr unsigned kCommandMods = static_cast<unsigned>(ImGuiMod_Ctrl)
                                  | static_cast<unsigned>(ImGuiMod_Alt)
                                  | static_cast<unsigned>(ImGuiMod_Super);

ImGuiKey KeyOf(ImGuiKeyChord chord) noexcept {
  return static_cast<ImGuiKey>(static_cast<unsigned>(chord) & ~kModMask);
}

bool InRange(ImGuiKey key, ImGuiKey first, ImGuiKey last) noexcept {
  return key >= first && key <= last;
}

// The offset of `key` from `first` as a character after `base`: 'A' + 2 for ImGuiKey_C.
std::string Offset(ImGuiKey key, ImGuiKey first, char base) {
  return {static_cast<char>(base + (key - first))};
}

std::string KeyName(ImGuiKey key) {
  if (InRange(key, ImGuiKey_A, ImGuiKey_Z)) {
    return Offset(key, ImGuiKey_A, 'A');
  }
  if (InRange(key, ImGuiKey_0, ImGuiKey_9)) {
    return Offset(key, ImGuiKey_0, '0');
  }
  if (InRange(key, ImGuiKey_Keypad0, ImGuiKey_Keypad9)) {
    return "Num" + Offset(key, ImGuiKey_Keypad0, '0');
  }
  if (InRange(key, ImGuiKey_F1, ImGuiKey_F24)) {
    return "F" + std::to_string(key - ImGuiKey_F1 + 1);
  }
  const auto named = std::ranges::find(kKeyNames, key, &NamedKey::first);
  if (named != kKeyNames.end()) {
    return std::string(named->second);
  }
  // GetKeyName reads a static table and needs no context.
  return key >= ImGuiKey_NamedKey_BEGIN && key < ImGuiKey_NamedKey_END ? ImGui::GetKeyName(key)
                                                                       : "?";
}

bool IsCharacterKey(ImGuiKey key) noexcept {
  return InRange(key, ImGuiKey_0, ImGuiKey_9) || InRange(key, ImGuiKey_A, ImGuiKey_Z)
         || InRange(key, ImGuiKey_Keypad0, ImGuiKey_KeypadEqual)
         || InRange(key, ImGuiKey_Apostrophe, ImGuiKey_GraveAccent) || key == ImGuiKey_Space;
}

// Keys a text field uses to move the cursor, edit, confirm or cancel.
bool IsEditingKey(ImGuiKey key) noexcept {
  return InRange(key, ImGuiKey_Tab, ImGuiKey_Escape);
}

ImGuiInputFlags FlagsOf(const Command& command) noexcept {
  auto flags = static_cast<unsigned>(ImGuiInputFlags_RouteGlobal);
  if (command.repeat) {
    flags |= static_cast<unsigned>(ImGuiInputFlags_Repeat);
  }
  return static_cast<ImGuiInputFlags>(flags);
}

// Offers both chords of `command` to ImGui, even after the first matched, because a chord
// not offered this frame has no route in the next. True when either fired and may run.
bool Pressed(const Command& command, bool typing) {
  bool pressed = false;
  for (const ImGuiKeyChord chord : {command.shortcut, command.alternate_shortcut}) {
    if (chord != ImGuiKey_None && ImGui::Shortcut(chord, FlagsOf(command))
        && !(typing && ConflictsWithTyping(chord))) {
      pressed = true;
    }
  }
  return pressed;
}

}  // namespace

std::string FormatChord(ImGuiKeyChord chord) {
  // ImGui's Mac behaviour swaps the keys: a Ctrl chord is pressed with Cmd, a Super one with Ctrl.
  const bool mac = ImGui::GetCurrentContext() != nullptr && ImGui::GetIO().ConfigMacOSXBehaviors;
  std::string text;
  for (const auto& [modifier, name] : kModifierNames) {
    if ((static_cast<unsigned>(chord) & static_cast<unsigned>(modifier)) == 0U) {
      continue;
    }
    if (mac && modifier == ImGuiMod_Ctrl) {
      text.append("Cmd");
    } else if (mac && modifier == ImGuiMod_Super) {
      text.append("Ctrl");
    } else {
      text.append(name);
    }
    text.append("+");
  }
  const ImGuiKey key = KeyOf(chord);
  if (key != ImGuiKey_None) {
    text += KeyName(key);
  } else if (!text.empty()) {
    text.pop_back();  // a modifier on its own: no trailing '+'
  }
  return text;
}

bool ConflictsWithTyping(ImGuiKeyChord chord) noexcept {
  if ((static_cast<unsigned>(chord) & kCommandMods) != 0U) {
    return false;
  }
  const ImGuiKey key = KeyOf(chord);
  return IsCharacterKey(key) || IsEditingKey(key);
}

std::string DispatchShortcuts(CommandRegistry& registry) {
  const bool typing = ImGui::GetIO().WantTextInput;
  const Command* pressed = nullptr;
  for (const Command& command : registry.All()) {
    // Pressed() runs for every command, after a match too, to keep every route alive.
    if (Pressed(command, typing) && pressed == nullptr && CommandRegistry::IsEnabled(command)) {
      pressed = &command;
    }
  }
  if (pressed == nullptr) {
    return {};
  }
  std::string id = pressed->id;
  return registry.Run(id) ? id : std::string();
}

}  // namespace dsb::app_ui
