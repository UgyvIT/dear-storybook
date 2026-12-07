#include "widgets/pill_dropdown.h"

#include <cfloat>
#include <cmath>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "theme/color.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr float kPadding = 10.0F;
constexpr float kGap = 6.0F;
constexpr float kPopupGap = 4.0F;
constexpr const char* kPopupId = "values";

ImVec2 Measure(std::string_view text) {
  return ImGui::CalcTextSize(text.data(), text.data() + text.size());
}

void DrawText(ImDrawList& list, float x, float centre_y, std::string_view text,
              const ImVec4& color) {
  const float height = Measure(text).y;
  list.AddText(ImVec2(std::round(x), std::round(centre_y - (height * 0.5F))), ToU32(color),
               text.data(), text.data() + text.size());
}

ImVec4 FillOf(const Palette& p, bool open, bool hovered) {
  if (open) {
    return p.bg_selected;
  }
  return hovered ? p.bg_hover : p.bg_raised;
}

// The values, each a selectable row with a check before the selected one.
bool DrawValues(const Tokens& tokens, std::span<const std::string> values, int& selected) {
  const std::string check = assets::IconUtf8(icons::kCheck);
  const float check_width = Measure(check).x + tokens.Px(kGap);
  bool changed = false;
  for (int index = 0; std::cmp_less(index, values.size()); ++index) {
    const IdScope id(index);
    const bool current = index == selected;
    const ImVec2 row = ImGui::GetCursorScreenPos();
    if (ImGui::Selectable("##value", current)) {
      changed = index != selected;
      selected = index;
    }
    if (current) {
      ImGui::SetItemDefaultFocus();
      ImGui::GetWindowDrawList()->AddText(row, ToU32(tokens.colors->accent), check.c_str());
    }
    ImGui::SameLine(0.0F, 0.0F);
    ImGui::SetCursorScreenPos(ImVec2(row.x + check_width, row.y));
    ImGui::TextUnformatted(values[static_cast<std::size_t>(index)].c_str());
  }
  return changed;
}

}  // namespace

float PillButtonWidth(const Tokens& tokens, std::string_view label, std::string_view value) {
  const std::string chevron = assets::IconUtf8(icons::kChevronDown);
  const float padding = tokens.Px(kPadding);
  const float gap = tokens.Px(kGap);
  const float label_width = label.empty() ? 0.0F : Measure(label).x + gap;
  return std::round(padding + label_width + Measure(value).x + gap + Measure(chevron).x + padding);
}

bool PillButton(const Tokens& tokens, const char* id, std::string_view label,
                std::string_view value, bool open) {
  const Palette& p = *tokens.colors;
  const std::string chevron = assets::IconUtf8(icons::kChevronDown);
  const float padding = tokens.Px(kPadding);
  const float gap = tokens.Px(kGap);
  const float label_width = label.empty() ? 0.0F : Measure(label).x + gap;
  const float width = PillButtonWidth(tokens, label, value);
  const float height = std::round(ImGui::GetFrameHeight());

  const ImVec2 min = ImGui::GetCursorScreenPos();
  const ImVec2 max(min.x + width, min.y + height);
  const bool clicked =
      ImGui::InvisibleButton(id, ImVec2(width, height), ImGuiButtonFlags_EnableNav);
  const bool hovered = ImGui::IsItemHovered();

  ImDrawList& list = *ImGui::GetWindowDrawList();
  list.AddRectFilled(min, max, ToU32(FillOf(p, open, hovered)), height * 0.5F);
  list.AddRect(min, max, ToU32(open ? p.accent : p.border_subtle), height * 0.5F, tokens.Px(1.0F));
  const float centre_y = (min.y + max.y) * 0.5F;
  float x = min.x + padding;
  if (!label.empty()) {
    DrawText(list, x, centre_y, label, p.text_muted);
    x += label_width;
  }
  DrawText(list, x, centre_y, value, p.text_primary);
  x += Measure(value).x + gap;
  DrawText(list, x, centre_y, chevron, hovered || open ? p.text_primary : p.text_secondary);
  return clicked;
}

bool PillDropdown(const Tokens& tokens, const char* id, std::string_view label,
                  std::span<const std::string> values, int& selected) {
  const IdScope scope(id);
  const bool valid = selected >= 0 && std::cmp_less(selected, values.size());
  const std::string_view value =
      valid ? std::string_view(values[static_cast<std::size_t>(selected)]) : std::string_view("-");
  const bool open = ImGui::IsPopupOpen(kPopupId);
  if (PillButton(tokens, "pill", label, value, open)) {
    ImGui::OpenPopup(kPopupId);
  }
  if (!ImGui::IsPopupOpen(kPopupId)) {
    return false;
  }
  const ImVec2 below(ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y + tokens.Px(kPopupGap));
  ImGui::SetNextWindowPos(below);
  // At least as wide as the pill, so the list reads as its continuation.
  ImGui::SetNextWindowSizeConstraints(ImVec2(ImGui::GetItemRectSize().x, 0.0F),
                                      ImVec2(FLT_MAX, FLT_MAX));
  const StyleScope padding(ImGuiStyleVar_WindowPadding, ImVec2(tokens.Px(4.0F), tokens.Px(4.0F)));
  if (!ImGui::BeginPopup(kPopupId)) {
    return false;
  }
  const bool changed = DrawValues(tokens, values, selected);
  ImGui::EndPopup();
  return changed;
}

}  // namespace dsb::app_ui
