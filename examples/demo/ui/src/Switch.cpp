#include "demo/ui/Switch.h"

#include <algorithm>
#include <cmath>

#include <imgui.h>

#include "Draw.h"
#include "Toggle.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

// Off is an outlined well like an empty checkbox, on is filled with the accent, and the thumb
// moves from left to right: the state reads from the position as well as the fill.
void DrawTrack(ImDrawList& list, ImVec2 min, const SwitchMetrics& track, bool on, bool hovered) {
  const Theme& theme = CurrentTheme();
  const Palette& c = theme.colors;
  const ImVec2 max(min.x + track.width, min.y + track.height);
  const float radius = track.height * 0.5F;
  if (on) {
    detail::DrawBox(list, min, max,
                    {.fill = hovered ? c.accent.fillHovered : c.accent.fill, .rounding = radius});
  } else {
    detail::DrawBox(list, min, max,
                    {.fill = hovered ? c.subtleHovered : c.sunken,
                     .border = hovered ? c.textSecondary : c.textMuted,
                     .borderWidth = theme.metrics.borderWidth,
                     .rounding = radius});
  }
  // Inset far enough that the off outline stays clear of the thumb.
  const float inset = std::max(std::round(track.height * 0.15F), 2.0F * theme.metrics.borderWidth);
  const float centre_x = on ? max.x - radius : min.x + radius;
  list.AddCircleFilled(ImVec2(centre_x, min.y + radius), radius - inset,
                       detail::Faded(on ? c.accent.onFill : c.textSecondary));
}

}  // namespace

SwitchResult Switch(const char* id, const SwitchProps& props) {
  const Theme& theme = CurrentTheme();
  const SwitchMetrics& track = theme.metrics.toggle.ForSize(props.size);
  ImGui::BeginDisabled(props.disabled);
  const detail::ToggleRow row = detail::ToggleItem(
      id, ImVec2(track.width, track.height),
      {.label = props.label, .fontSize = theme.metrics.ForSize(props.size).fontSize});
  DrawTrack(*ImGui::GetWindowDrawList(), row.controlMin, track, props.on, row.hovered);
  ImGui::EndDisabled();
  return {.changed = row.clicked, .on = row.clicked != props.on, .hovered = row.hovered};
}

}  // namespace demo::ui
