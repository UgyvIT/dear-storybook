// The canvas toolbar's story controls: the background the story is drawn on, and the
// interaction states forced onto it.

#include <array>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "panels/canvas_panel.h"
#include "theme/color.h"
#include "widgets/pill_dropdown.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr float kPillGap = 6.0F;
constexpr float kCheckGap = 6.0F;
constexpr const char* kStatesPopup = "states";

// A forced state's name and its flag.
struct StateToggle {
  std::string_view name;
  bool ForcedState::* flag;
};

constexpr std::array<StateToggle, 6> kStates{{
    {.name = "Hover", .flag = &ForcedState::hover},
    {.name = "Pressed", .flag = &ForcedState::pressed},
    {.name = "Focus", .flag = &ForcedState::focus},
    {.name = "Disabled", .flag = &ForcedState::disabled},
    {.name = "Loading", .flag = &ForcedState::loading},
    {.name = "Error", .flag = &ForcedState::error},
}};

// "None", the one forced state's name ("Hover"), or how many are forced ("3 states"): a list
// of names would widen the pill until the toolbar drops it, and the open popup with it.
std::string StatesLabel(const ForcedState& forced) {
  std::string_view only;
  int count = 0;
  for (const StateToggle& state : kStates) {
    if (forced.*state.flag) {
      only = state.name;
      ++count;
    }
  }
  if (count == 0) {
    return "None";
  }
  return count == 1 ? std::string(only) : std::format("{} states", count);
}

// One row per state, a check before those that are on; rows toggle and the popup stays open.
void DrawStateRows(const Tokens& tokens, ForcedState& forced) {
  const std::string check = assets::IconUtf8(icons::kCheck);
  const float indent = ImGui::CalcTextSize(check.c_str()).x + tokens.Px(kCheckGap);
  for (const StateToggle& state : kStates) {
    const IdScope id(state.name);
    bool& on = forced.*state.flag;
    const ImVec2 row = ImGui::GetCursorScreenPos();
    if (ImGui::Selectable("##state", on, ImGuiSelectableFlags_NoAutoClosePopups)) {
      on = !on;
    }
    if (on) {
      ImGui::GetWindowDrawList()->AddText(row, ToU32(tokens.colors->accent), check.c_str());
    }
    ImGui::SameLine(0.0F, 0.0F);
    ImGui::SetCursorScreenPos(ImVec2(row.x + indent, row.y));
    ImGui::TextUnformatted(state.name.data(), state.name.data() + state.name.size());
  }
}

// The pill that picks the background the story is drawn on.
void BackgroundPill(const Tokens& tokens, const std::vector<std::string>& backgrounds,
                    std::string& background) {
  int selected = 0;
  for (std::size_t index = 0; index < backgrounds.size(); ++index) {
    if (backgrounds[index] == background) {
      selected = static_cast<int>(index);
    }
  }
  if (PillDropdown(tokens, "##background", "Background", backgrounds, selected)) {
    background = backgrounds.at(static_cast<std::size_t>(selected));
  }
}

}  // namespace

void CanvasPanel::DrawStoryControls(const AppContext& app, float right) {
  const Tokens& tokens = *app.tokens;
  const std::vector<std::string>& backgrounds = app.service->Modes().backgrounds;
  std::string& background = app.state->canvas.background;
  const std::string states = StatesLabel(app.state->forced);
  // A host that offers no backgrounds leaves nothing to pick: only the states show.
  const bool pick_background = !backgrounds.empty();
  const float gap = tokens.Px(kPillGap);
  // Measured from the left: the font atlas packs glyphs in the order they are first asked for,
  // and the images the tests compare were drawn from that packing.
  float width = 0.0F;
  if (pick_background) {
    width += PillButtonWidth(tokens, "Background", background) + gap;
  }
  width += PillButtonWidth(tokens, "State", states);
  // All pills or none: a narrow canvas drops them rather than overlap the restart button.
  if (ImGui::GetCursorScreenPos().x + width > right) {
    return;
  }
  if (pick_background) {
    BackgroundPill(tokens, backgrounds, background);
    ImGui::SameLine(0.0F, gap);
  }
  const IdScope scope("states");
  const bool open = ImGui::IsPopupOpen(kStatesPopup);
  if (PillButton(tokens, "pill", "State", states, open)) {
    ImGui::OpenPopup(kStatesPopup);
  }
  const ImVec2 below(ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y + tokens.Px(4.0F));
  ImGui::SetNextWindowPos(below);
  if (ImGui::BeginPopup(kStatesPopup)) {
    DrawStateRows(tokens, app.state->forced);
    ImGui::EndPopup();
  }
}

}  // namespace dsb::app_ui
