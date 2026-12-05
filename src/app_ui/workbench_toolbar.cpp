#include "workbench_toolbar.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <iterator>
#include <string>
#include <vector>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "shortcuts.h"
#include "theme/color.h"
#include "widgets/icon_button.h"
#include "widgets/key_hint.h"
#include "widgets/pill_dropdown.h"
#include "widgets/scopes.h"
#include "widgets/text.h"
#include "widgets/tooltip.h"

namespace dsb::app_ui {
namespace {

constexpr float kGroupGap = 20.0F;
constexpr float kPillGap = 6.0F;
constexpr float kPaletteButtonWidth = 200.0F;
constexpr std::string_view kAutoViewport = "auto";
constexpr std::string_view kUiScaleLabel = "UI";

int IndexOf(const std::vector<std::string>& values, std::string_view value) {
  const auto found = std::ranges::find(values, value);
  return found == values.end() ? 0 : static_cast<int>(std::distance(values.begin(), found));
}

// A pill for one axis; nothing when the axis has a single value, as there is nothing to pick.
bool AxisPill(const Tokens& tokens, const char* id, std::string_view label,
              const std::vector<std::string>& values, int& selected) {
  if (values.size() < 2) {
    return false;
  }
  ImGui::SameLine(0.0F, tokens.Px(kPillGap));
  return PillDropdown(tokens, id, label, values, selected);
}

void TextAxis(const Tokens& tokens, const char* id, std::string_view label,
              const std::vector<std::string>& values, std::string& value) {
  int selected = IndexOf(values, value);
  if (AxisPill(tokens, id, label, values, selected)) {
    value = values.at(static_cast<std::size_t>(selected));
  }
}

void ViewportAxis(const Tokens& tokens, const ModeSpace& space, Viewport& viewport) {
  std::vector<std::string> names{std::string(kAutoViewport)};
  for (const Viewport& preset : space.viewports) {
    names.push_back(preset.preset);
  }
  int selected = viewport.IsAuto() ? 0 : IndexOf(names, viewport.preset);
  if (AxisPill(tokens, "##viewport", "Viewport", names, selected)) {
    viewport =
        selected == 0 ? Viewport{} : space.viewports.at(static_cast<std::size_t>(selected - 1));
  }
}

void ScaleAxis(const Tokens& tokens, const ModeSpace& space, int& scale_percent) {
  std::vector<std::string> names;
  names.reserve(space.scales.size());
  for (const int scale : space.scales) {
    names.push_back(std::format("{}%", scale));
  }
  const auto found = std::ranges::find(space.scales, scale_percent);
  int selected = found == space.scales.end()
                     ? 0
                     : static_cast<int>(std::distance(space.scales.begin(), found));
  if (AxisPill(tokens, "##scale", "Scale", names, selected)) {
    scale_percent = space.scales.at(static_cast<std::size_t>(selected));
  }
}

void DrawBrand(const Tokens& tokens, std::string_view program) {
  ImGui::AlignTextToFramePadding();
  {
    const ColorScope accent(ImGuiCol_Text, tokens.colors->accent);
    ImGui::TextUnformatted(assets::IconUtf8(icons::kBookOpen).c_str());
  }
  ImGui::SameLine();
  {
    const FontScope strong(tokens.fonts.semibold, type_size::kBody);
    ImGui::TextUnformatted("DearStorybook");
  }
  if (!program.empty()) {
    ImGui::SameLine();
    Text(tokens, program, TextTone::kMuted);
  }
}

// The palette as a search icon alone, for a toolbar too narrow for the field; it ends `right`.
void DrawCompactPaletteButton(const AppContext& app, float right) {
  ImGui::SameLine();
  ImGui::SetCursorPosX(right - ImGui::GetFrameHeight());
  const std::string keys = FormatChord(shortcut::kCommandPalette);
  if (IconButton(*app.tokens, "##palette", icons::kSearch,
                 {.tooltip = "Command palette", .keys = keys})) {
    app.commands->Run("workbench.command-palette");
  }
}

// A field-like button that opens the command palette, showing its shortcut; it ends `right`.
void DrawPaletteButton(const AppContext& app, float right) {
  const Tokens& tokens = *app.tokens;
  const Palette& p = *tokens.colors;
  const float width = tokens.Px(kPaletteButtonWidth);
  const float height = ImGui::GetFrameHeight();
  ImGui::SameLine();
  ImGui::SetCursorPosX(right - width);
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const ImVec2 max(min.x + width, min.y + height);
  if (ImGui::InvisibleButton("##palette", ImVec2(width, height), ImGuiButtonFlags_EnableNav)) {
    app.commands->Run("workbench.command-palette");
  }
  const bool hovered = ImGui::IsItemHovered();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const float radius = tokens.Px(metrics::kRadiusControl);
  list.AddRectFilled(min, max, ToU32(hovered ? p.bg_hover : p.bg_sunken), radius);
  list.AddRect(min, max, ToU32(p.border_subtle), radius, tokens.Px(1.0F));
  const std::string label = assets::IconUtf8(icons::kSearch) + "  Search";
  const float text_y = std::round(min.y + ((height - ImGui::GetFontSize()) * 0.5F));
  list.AddText(ImVec2(min.x + tokens.Px(metrics::kFramePadding.x), text_y),
               ToU32(hovered ? p.text_secondary : p.text_muted), label.c_str());
  const std::string keys = FormatChord(shortcut::kCommandPalette);
  const ImVec2 hint = KeyHintSize(tokens, keys);
  const float inset = std::floor((height - hint.y) * 0.5F);
  DrawKeyHint(list, ImVec2(max.x - inset - hint.x, min.y + inset), tokens, keys);
}

std::vector<std::string> UiScaleNames() {
  std::vector<std::string> names;
  names.reserve(kUiScaleSteps.size());
  for (const int step : kUiScaleSteps) {
    names.push_back(std::format("{}%", step));
  }
  return names;
}

// The interface size, as a pill that ends at `right`; left out when it would run into the
// mode pills, which end at `taken` (the keyboard and the palette still reach it).
void DrawUiScalePill(const Tokens& tokens, AppState& state, float right, float taken) {
  static const std::vector<std::string> kNames = UiScaleNames();
  const auto* const found = std::ranges::find(kUiScaleSteps, state.ui_scale_percent);
  int selected = found == kUiScaleSteps.end()
                     ? 0
                     : static_cast<int>(std::distance(kUiScaleSteps.begin(), found));
  const float width =
      PillButtonWidth(tokens, kUiScaleLabel, kNames.at(static_cast<std::size_t>(selected)));
  if (right - width < taken + tokens.Px(kPillGap)) {
    return;
  }
  ImGui::SameLine();
  ImGui::SetCursorPosX(right - width);
  if (PillDropdown(tokens, "##ui-scale", kUiScaleLabel, kNames, selected)) {
    state.ui_scale_percent = kUiScaleSteps.at(static_cast<std::size_t>(selected));
  }
  static_cast<void>(ItemTooltip(tokens, "Interface size", FormatChord(shortcut::kLargerInterface)));
}

void DrawChromeSwitch(const Tokens& tokens, AppState& state, float right) {
  const bool dark = state.chrome_theme == ChromeTheme::kDark;
  ImGui::SameLine();
  ImGui::SetCursorPosX(right - ImGui::GetFrameHeight());
  if (IconButton(tokens, "##chrome-theme", dark ? icons::kSun : icons::kMoon,
                 {.tooltip = dark ? "Light workbench" : "Dark workbench"})) {
    state.chrome_theme = dark ? ChromeTheme::kLight : ChromeTheme::kDark;
  }
}

// The toolbar's right end, from the right: the theme switch, the palette and the interface
// size, which must all stay clear of the mode pills ending at `taken`. A narrow toolbar shows
// the palette as an icon, and then leaves the size out (the keyboard still changes it).
void DrawRightGroup(const AppContext& app, float right, float taken) {
  const Tokens& tokens = *app.tokens;
  const float palette_right = right - ImGui::GetFrameHeight() - tokens.Px(kGroupGap);
  const float palette_left = palette_right - tokens.Px(kPaletteButtonWidth);
  if (palette_left < taken + tokens.Px(kGroupGap)) {
    DrawCompactPaletteButton(app, palette_right);
  } else {
    DrawUiScalePill(tokens, *app.state, palette_left - tokens.Px(kPillGap), taken);
    DrawPaletteButton(app, palette_right);
  }
  DrawChromeSwitch(tokens, *app.state, right);
}

}  // namespace

void DrawWorkbenchToolbar(const AppContext& app, const ModeSpace& space, std::string_view program) {
  const Tokens& tokens = *app.tokens;
  const float right = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
  Mode& mode = app.state->mode;
  DrawBrand(tokens, program);
  ImGui::SameLine(0.0F, tokens.Px(kGroupGap));
  ImGui::Dummy(ImVec2());
  TextAxis(tokens, "##theme", "Theme", space.themes, mode.theme);
  TextAxis(tokens, "##accent", "Accent", space.accents, mode.accent);
  TextAxis(tokens, "##density", "Density", space.densities, mode.density);
  TextAxis(tokens, "##locale", "Locale", space.locales, mode.locale);
  ScaleAxis(tokens, space, mode.scale_percent);
  ViewportAxis(tokens, space, mode.viewport);
  DrawRightGroup(app, right, ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x);
}

}  // namespace dsb::app_ui
