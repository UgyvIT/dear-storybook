#include "demo/ui/RadioGroup.h"

#include <cmath>
#include <cstddef>

#include <imgui.h>

#include "Draw.h"
#include "Field.h"
#include "Toggle.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

// An unchosen option is an outlined well like an empty checkbox; the chosen one is filled with
// the accent and has a dot, so the choice reads without colour.
void DrawRadio(ImDrawList& list, ImVec2 min, bool chosen, bool hovered) {
  const Theme& theme = CurrentTheme();
  const Palette& c = theme.colors;
  const float radius = theme.metrics.toggle.box * 0.5F;
  const ImVec2 centre(min.x + radius, min.y + radius);
  if (chosen) {
    list.AddCircleFilled(centre, radius,
                         detail::Faded(hovered ? c.accent.fillHovered : c.accent.fill));
    list.AddCircleFilled(centre, std::round(radius * 0.4F), detail::Faded(c.accent.onFill));
    return;
  }
  const float border = theme.metrics.borderWidth;
  list.AddCircleFilled(centre, radius, detail::Faded(hovered ? c.subtleHovered : c.sunken));
  list.AddCircle(centre, radius - (border * 0.5F),
                 detail::Faded(hovered ? c.textSecondary : c.textMuted), 0, border);
}

}  // namespace

RadioGroupResult RadioGroup(const char* id, const RadioGroupProps& props) {
  const Theme& theme = CurrentTheme();
  const Metrics& m = theme.metrics;
  RadioGroupResult result{.changed = false, .selected = props.selected, .hovered = -1};
  ImGui::PushID(id);
  ImGui::BeginDisabled(props.disabled);
  ImGui::BeginGroup();
  detail::FieldLabel(props.label);
  // Options sit closer together than separate components, so they read as one group.
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                      ImVec2(ImGui::GetStyle().ItemSpacing.x, std::round(m.spacing * 0.5F)));
  const float box = m.toggle.box;
  for (std::size_t i = 0; i < props.options.size(); ++i) {
    const int index = static_cast<int>(i);
    if (props.horizontal && i > 0) {
      ImGui::SameLine(0.0F, 2.0F * m.spacing);
    }
    ImGui::PushID(index);
    const detail::ToggleRow row = detail::ToggleItem(
        "##option", ImVec2(box, box), {.label = props.options[i], .fontSize = m.type.body});
    ImGui::PopID();
    DrawRadio(*ImGui::GetWindowDrawList(), row.controlMin, index == props.selected, row.hovered);
    if (row.clicked && index != props.selected) {
      result.changed = true;
      result.selected = index;
    }
    if (row.hovered) {
      result.hovered = index;
    }
  }
  ImGui::PopStyleVar();
  ImGui::EndGroup();
  ImGui::EndDisabled();
  ImGui::PopID();
  return result;
}

}  // namespace demo::ui
