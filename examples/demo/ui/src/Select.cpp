#include "demo/ui/Select.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string_view>
#include <utility>

#include <imgui.h>

#include "Draw.h"
#include "Field.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

// The id of the option list, under the select's own id.
constexpr const char* kPopup = "##options";

// The chosen option, or nothing for an index outside the options.
std::optional<std::string_view> Chosen(const SelectProps& props) {
  if (props.selected < 0 || !std::cmp_less(props.selected, props.options.size())) {
    return std::nullopt;
  }
  return props.options[static_cast<std::size_t>(props.selected)];
}

// Text sits as far from the edge as in a text field, so fields in a form line up.
float TextInset() {
  return std::round(CurrentTheme().metrics.ForSize(Size::Medium).paddingX * 0.75F);
}

struct FieldOutcome {
  bool clicked = false;
  ImVec2 min{};
  ImVec2 max{};
};

// The closed select: a field box with the choice or the placeholder, and a chevron.
FieldOutcome DrawField(const SelectProps& props, float width, bool open) {
  const Theme& theme = CurrentTheme();
  const Palette& c = theme.colors;
  const ControlMetrics& control = theme.metrics.ForSize(Size::Medium);
  const detail::ScopedFont font(theme.fonts.regular, control.fontSize);
  FieldOutcome outcome;
  outcome.clicked =
      ImGui::InvisibleButton("##field", ImVec2(width, control.height), ImGuiButtonFlags_EnableNav);
  const bool hovered = ImGui::IsItemHovered();
  outcome.min = ImGui::GetItemRectMin();
  outcome.max = ImGui::GetItemRectMax();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  detail::DrawFieldBox(list, outcome.min, outcome.max, {.hovered = hovered, .active = open});

  const float inset = TextInset();
  const float chevron = std::round(ImGui::GetFontSize() * 0.6F);
  const ImVec2 centre(outcome.max.x - inset - (chevron * 0.5F),
                      std::round((outcome.min.y + outcome.max.y) * 0.5F));
  detail::DrawChevron(list, centre, chevron, c.textSecondary);
  const std::optional<std::string_view> chosen = Chosen(props);
  const std::string_view text = chosen.value_or(props.placeholder);
  const float room = width - (2.0F * inset) - chevron - theme.metrics.spacing;
  const detail::FittedText fitted = detail::FitText(text, std::max(0.0F, room));
  detail::DrawText(
      list, ImVec2(outcome.min.x + inset, detail::CentredTextTop(outcome.min.y, control.height)),
      chosen ? c.text : c.textMuted, fitted);
  if (fitted.truncated && ImGui::BeginItemTooltip()) {
    ImGui::TextUnformatted(text.data(), text.data() + text.size());
    ImGui::EndTooltip();
  }
  if (hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  return outcome;
}

// One row of the open list; the chosen option carries a check at its right end.
bool Option(std::string_view text, bool chosen, float width) {
  const Theme& theme = CurrentTheme();
  const float height = theme.metrics.ForSize(Size::Small).height;
  const bool clicked =
      ImGui::Selectable("##option", chosen, ImGuiSelectableFlags_None, ImVec2(width, height));
  const ImVec2 min = ImGui::GetItemRectMin();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const float inset = TextInset();
  const float check = theme.metrics.toggle.box;
  const detail::FittedText fitted =
      detail::FitText(text, std::max(0.0F, width - (2.0F * inset) - check));
  detail::DrawText(list, ImVec2(min.x + inset, detail::CentredTextTop(min.y, height)),
                   theme.colors.text, fitted);
  if (chosen) {
    const ImVec2 check_min(min.x + width - inset - check,
                           std::floor(min.y + ((height - check) * 0.5F)));
    detail::DrawCheck(list, check_min, check, theme.colors.text);
  }
  return clicked;
}

// Places the next window, the open list of `height`, under the field, or above it where it would
// cross the bottom of the screen and fits there. Where it fits on neither side it takes the
// roomier one, and scrolls. Dear ImGui keeps no window placed this way on the screen itself.
void PlaceList(ImVec2 field_min, ImVec2 field_max, float height) {
  const ImGuiViewport& screen = *ImGui::GetMainViewport();
  const float gap = CurrentTheme().metrics.field.helperGap;
  const float below = screen.WorkPos.y + screen.WorkSize.y - (field_max.y + gap);
  const float above = field_min.y - gap - screen.WorkPos.y;
  const bool under = height <= below || below >= above;
  // Anchored by its edge next to the field, whatever height the list ends up with.
  ImGui::SetNextWindowPos(ImVec2(field_min.x, under ? field_max.y + gap : field_min.y - gap),
                          ImGuiCond_Always, ImVec2(0.0F, under ? 0.0F : 1.0F));
  ImGui::SetNextWindowSizeConstraints(ImVec2(0.0F, 0.0F),
                                      ImVec2(FLT_MAX, std::max(under ? below : above, 0.0F)));
}

// The open list next to the field, at least as wide as the field and as wide as its longest
// option; returns the option clicked this frame.
std::optional<int> OptionList(const SelectProps& props, ImVec2 field_min, ImVec2 field_max) {
  const Theme& theme = CurrentTheme();
  const detail::ScopedFont font(theme.fonts.regular, theme.metrics.ForSize(Size::Medium).fontSize);
  float width = field_max.x - field_min.x;
  for (const std::string_view option : props.options) {
    const float text = ImGui::CalcTextSize(option.data(), option.data() + option.size()).x;
    width = std::max(width, text + (2.0F * TextInset()) + theme.metrics.toggle.box);
  }
  const float padding = std::round(theme.metrics.spacing * 0.5F);
  const auto rows = static_cast<float>(props.options.size());
  PlaceList(field_min, field_max,
            (rows * theme.metrics.ForSize(Size::Small).height) + (2.0F * padding));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padding, padding));
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0F, 0.0F));
  const bool open = ImGui::BeginPopup(kPopup);
  ImGui::PopStyleVar(2);
  if (!open) {
    return std::nullopt;
  }
  if (props.disabled) {  // disabled while the list was open: it closes, and nothing is chosen
    ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
    return std::nullopt;
  }
  std::optional<int> clicked;
  for (std::size_t i = 0; i < props.options.size(); ++i) {
    const int index = static_cast<int>(i);
    ImGui::PushID(index);
    if (Option(props.options[i], index == props.selected, width)) {
      clicked = index;
    }
    ImGui::PopID();
  }
  ImGui::EndPopup();
  return clicked;
}

}  // namespace

SelectResult Select(const char* id, const SelectProps& props) {
  SelectResult result{.changed = false, .selected = props.selected, .open = false};
  ImGui::PushID(id);
  ImGui::BeginDisabled(props.disabled);
  ImGui::BeginGroup();
  detail::FieldLabel(props.label);
  const FieldOutcome field =
      DrawField(props, detail::FieldWidth(props.width), ImGui::IsPopupOpen(kPopup));
  ImGui::EndGroup();
  ImGui::EndDisabled();
  if (field.clicked) {
    ImGui::OpenPopup(kPopup);
  }
  if (const std::optional<int> clicked = OptionList(props, field.min, field.max)) {
    result.changed = *clicked != props.selected;
    result.selected = *clicked;
  }
  result.open = ImGui::IsPopupOpen(kPopup);
  ImGui::PopID();
  return result;
}

}  // namespace demo::ui
