#include "workbench_toolbar.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "mode_choices.h"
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
constexpr std::string_view kUiScaleLabel = "UI";
constexpr const char* kProduct = "DearStorybook";

// What the toolbar's left side shows. When it would run into the right group, the mode pills
// drop their labels first (a tooltip still names the axis), then the program's name goes.
struct LeftParts {
  bool labels = true;
  bool program = true;
};

void DrawBrand(const Tokens& tokens, std::string_view program) {
  ImGui::AlignTextToFramePadding();
  {
    const ColorScope accent(ImGuiCol_Text, tokens.colors->accent);
    ImGui::TextUnformatted(assets::IconUtf8(icons::kBookOpen).c_str());
  }
  ImGui::SameLine();
  {
    const FontScope strong(tokens.fonts.semibold, type_size::kBody);
    ImGui::TextUnformatted(kProduct);
  }
  if (!program.empty()) {
    ImGui::SameLine();
    Text(tokens, program, TextTone::kMuted);
  }
}

std::string_view SelectedName(const ModeChoice& choice) {
  const bool valid = choice.selected >= 0 && std::cmp_less(choice.selected, choice.names.size());
  return valid ? std::string_view(choice.names[static_cast<std::size_t>(choice.selected)]) : "-";
}

// The width of the brand and the mode pills with `parts`, as DrawWorkbenchToolbar lays them out.
float LeftWidth(const Tokens& tokens, std::string_view program,
                const std::vector<ModeChoice>& choices, LeftParts parts) {
  const float spacing = ImGui::GetStyle().ItemSpacing.x;
  float width = ImGui::CalcTextSize(assets::IconUtf8(icons::kBookOpen).c_str()).x + spacing;
  {
    const FontScope strong(tokens.fonts.semibold, type_size::kBody);
    width += ImGui::CalcTextSize(kProduct).x;
  }
  if (parts.program && !program.empty()) {
    const std::string name(program);
    width += spacing + ImGui::CalcTextSize(name.c_str()).x;
  }
  width += tokens.Px(kGroupGap);
  for (const ModeChoice& choice : choices) {
    width += tokens.Px(kPillGap)
             + PillButtonWidth(tokens, parts.labels ? choice.label : "", SelectedName(choice));
  }
  return width;
}

// The most of the left side that leaves `room` for the right group at its narrowest; when even
// the least does not, the pills run under the right group's buttons.
LeftParts FitLeft(const Tokens& tokens, std::string_view program,
                  const std::vector<ModeChoice>& choices, float room) {
  for (const LeftParts parts : {LeftParts{}, LeftParts{.labels = false}}) {
    if (LeftWidth(tokens, program, choices, parts) <= room) {
      return parts;
    }
  }
  return {.labels = false, .program = false};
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
  const auto found = std::ranges::find(kUiScaleSteps, state.ui_scale_percent);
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
// size, which must all stay clear of the mode pills ending at `taken`. A narrow toolbar, or
// one whose pills went without labels, shows the palette as an icon, and then leaves the size
// out (the keyboard still changes it).
void DrawRightGroup(const AppContext& app, float right, float taken, bool labelled) {
  const Tokens& tokens = *app.tokens;
  const float palette_right = right - ImGui::GetFrameHeight() - tokens.Px(kGroupGap);
  const float palette_left = palette_right - tokens.Px(kPaletteButtonWidth);
  if (!labelled || palette_left < taken + tokens.Px(kGroupGap)) {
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
  const float avail = ImGui::GetContentRegionAvail().x;
  const float right = ImGui::GetCursorPosX() + avail;
  Mode& mode = app.state->mode;
  std::vector<ModeChoice> choices = ModeChoices(space, mode);
  // The right group at its narrowest: the theme switch and the palette's icon, each after a gap.
  const float right_group = 2.0F * (ImGui::GetFrameHeight() + tokens.Px(kGroupGap));
  const LeftParts parts = FitLeft(tokens, program, choices, avail - right_group);
  DrawBrand(tokens, parts.program ? program : std::string_view());
  ImGui::SameLine(0.0F, tokens.Px(kGroupGap));
  ImGui::Dummy(ImVec2());
  // A pill for every axis that offers a choice.
  for (ModeChoice& choice : choices) {
    ImGui::SameLine(0.0F, tokens.Px(kPillGap));
    const std::string id = "##" + std::string(ModeAxisId(choice.axis));
    if (PillDropdown(tokens, id.c_str(), parts.labels ? choice.label : "", choice.names,
                     choice.selected)) {
      PickModeValue(space, choice.axis, choice.selected, mode);
    }
    if (!parts.labels) {
      static_cast<void>(ItemTooltip(tokens, choice.label));
    }
  }
  DrawRightGroup(app, right, ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x, parts.labels);
}

}  // namespace dsb::app_ui
