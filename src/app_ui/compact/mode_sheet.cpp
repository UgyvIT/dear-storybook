#include "compact/mode_sheet.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <iterator>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "mode_choices.h"
#include "theme/color.h"
#include "ui_scale.h"
#include "widgets/icon_button.h"
#include "widgets/scopes.h"
#include "widgets/segmented.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr float kInset = 16.0F;
constexpr float kLabelGap = 6.0F;     // between a row's label and its control
constexpr float kRowGap = 14.0F;      // between rows
constexpr float kSectionGap = 10.0F;  // above a section's label
constexpr float kListRowHeight = 40.0F;
constexpr float kListPadding = 12.0F;

void Gap(const Tokens& tokens, float unscaled) {
  ImGui::Dummy(ImVec2(0.0F, tokens.Px(unscaled)));
}

void RowLabel(const Tokens& tokens, std::string_view label) {
  Text(tokens, label, TextTone::kSecondary);
  ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetStyle().ItemSpacing.y
                       + tokens.Px(kLabelGap));
}

// The values one under another, the selected one ticked: for a choice too wide for a row.
bool ListRows(const Tokens& tokens, std::span<const std::string> names, int& selected,
              float width) {
  const Palette& p = *tokens.colors;
  const ImVec2 spacing = ImGui::GetStyle().ItemSpacing;
  bool changed = false;
  for (int index = 0; std::cmp_less(index, names.size()); ++index) {
    const IdScope row(index);
    // The rows touch; the last keeps the spacing below it that any other control has.
    const bool last = std::cmp_equal(index + 1, names.size());
    const StyleScope touching(ImGuiStyleVar_ItemSpacing, last ? spacing : ImVec2(0.0F, 0.0F));
    const std::string& name = names[static_cast<std::size_t>(index)];
    const ImVec2 min = ImGui::GetCursorScreenPos();
    const ImVec2 max(min.x + width, min.y + tokens.Hit(kListRowHeight));
    if (ImGui::InvisibleButton("##row", ImVec2(width, max.y - min.y), ImGuiButtonFlags_EnableNav)
        && index != selected) {
      selected = index;
      changed = true;
    }
    const bool current = index == selected;
    ImDrawList& list = *ImGui::GetWindowDrawList();
    if (current || ImGui::IsItemHovered()) {
      list.AddRectFilled(min, max, ToU32(current ? p.bg_selected : p.bg_hover),
                         tokens.Px(metrics::kRadiusControl));
    }
    const float text_y = std::round(min.y + ((max.y - min.y - ImGui::GetFontSize()) * 0.5F));
    list.AddText(ImVec2(min.x + tokens.Px(kListPadding), text_y),
                 ToU32(current ? p.text_primary : p.text_secondary), name.c_str());
    if (current) {
      const std::string check = assets::IconUtf8(icons::kCheck);
      list.AddText(
          ImVec2(max.x - tokens.Px(kListPadding) - ImGui::CalcTextSize(check.c_str()).x, text_y),
          ToU32(p.text_primary), check.c_str());
    }
  }
  return changed;
}

// A labelled choice: segments across the row when they fit, a list otherwise.
bool ChoiceRow(const Tokens& tokens, std::string_view id, std::string_view label,
               std::span<const std::string> names, int& selected) {
  const float width = ImGui::GetContentRegionAvail().x;
  RowLabel(tokens, label);
  const IdScope scope(id);
  const bool changed = SegmentedWidth(tokens, names) <= width
                           ? Segmented(tokens, "##segments", names, selected, width)
                           : ListRows(tokens, names, selected, width);
  Gap(tokens, kRowGap - (ImGui::GetStyle().ItemSpacing.y / tokens.scale));
  return changed;
}

// The interface size as a stepper: smaller, the size, larger.
void SizeRow(const Tokens& tokens, int& percent) {
  const float width = ImGui::GetContentRegionAvail().x;
  RowLabel(tokens, "Interface size");
  const IdScope scope("ui-scale");
  const float height = std::round(ImGui::GetFrameHeight());
  const ImVec2 min = ImGui::GetCursorScreenPos();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  list.AddRectFilled(min, ImVec2(min.x + width, min.y + height), ToU32(tokens.colors->bg_sunken),
                     tokens.Px(metrics::kRadiusControl));
  if (IconButton(tokens, "##smaller", icons::kMinus, {.tooltip = "Smaller interface"})) {
    percent = SmallerUiScale(percent);
  }
  ImGui::SameLine();
  ImGui::SetCursorScreenPos(ImVec2(min.x + width - height, min.y));
  if (IconButton(tokens, "##larger", icons::kPlus, {.tooltip = "Larger interface"})) {
    percent = LargerUiScale(percent);
  }
  const std::string value = std::format("{}%", percent);
  const ImVec2 size = ImGui::CalcTextSize(value.c_str());
  list.AddText(ImVec2(std::round(min.x + ((width - size.x) * 0.5F)),
                      std::round(min.y + ((height - size.y) * 0.5F))),
               ToU32(tokens.colors->text_primary), value.c_str());
}

void Section(const Tokens& tokens, std::string_view title, bool first) {
  if (!first) {
    Gap(tokens, kSectionGap);
  }
  SectionLabel(tokens, title);
}

void StorySection(const AppContext& app) {
  const Tokens& tokens = *app.tokens;
  const ModeSpace& space = app.service->Modes();
  AppState& state = *app.state;
  Section(tokens, "Story", true);
  for (ModeChoice& choice : ModeChoices(space, state.mode)) {
    if (ChoiceRow(tokens, ModeAxisId(choice.axis), choice.label, choice.names, choice.selected)) {
      PickModeValue(space, choice.axis, choice.selected, state.mode);
    }
  }
  const std::vector<std::string>& backgrounds = space.backgrounds;
  if (backgrounds.size() < 2) {
    return;
  }
  const auto found = std::ranges::find(backgrounds, state.canvas.background);
  int selected =
      found == backgrounds.end() ? 0 : static_cast<int>(std::distance(backgrounds.begin(), found));
  if (ChoiceRow(tokens, "background", "Background", backgrounds, selected)) {
    state.canvas.background = backgrounds.at(static_cast<std::size_t>(selected));
  }
}

void WorkbenchSection(const AppContext& app) {
  const Tokens& tokens = *app.tokens;
  AppState& state = *app.state;
  Section(tokens, "Workbench", false);
  static const std::array<std::string, 2> kAppearances{"Dark", "Light"};
  int appearance = state.chrome_theme == ChromeTheme::kDark ? 0 : 1;
  if (ChoiceRow(tokens, "appearance", "Appearance", kAppearances, appearance)) {
    state.chrome_theme = appearance == 0 ? ChromeTheme::kDark : ChromeTheme::kLight;
  }
  SizeRow(tokens, state.ui_scale_percent);
}

}  // namespace

void ModeSheet::Draw(const AppContext& app) {
  if (!sheet_.Begin(*app.tokens, "##mode-sheet", kInset)) {
    return;
  }
  StorySection(app);
  WorkbenchSection(app);
  Gap(*app.tokens, kRowGap);
  sheet_.End(sheet_.ShouldClose());
}

}  // namespace dsb::app_ui
