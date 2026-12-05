#include "demo/ui/ProgressBar.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>

#include <imgui.h>

#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

// The indeterminate segment: its share of the track, the seconds one sweep takes, and where it
// rests with reduced motion.
constexpr float kSegmentShare = 0.3F;
constexpr double kSweepSeconds = 1.5;
constexpr float kStillPhase = 0.5F;

// Where the segment is in its sweep, from 0 (just before the track) to 1 (just past it).
float SweepPhase(bool still) {
  if (still) {
    return kStillPhase;
  }
  return static_cast<float>(std::fmod(ImGui::GetTime() / kSweepSeconds, 1.0));
}

// The line above the track: the label at the left, the percentage at the right.
void LabelLine(const ProgressBarProps& props, float value, float width) {
  const Theme& theme = CurrentTheme();
  const Metrics& m = theme.metrics;
  const detail::ScopedFont font(theme.fonts.regular, m.type.small);
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                      ImVec2(ImGui::GetStyle().ItemSpacing.x, m.field.labelGap));
  ImGui::Dummy(ImVec2(width, ImGui::GetFontSize()));
  ImGui::PopStyleVar();
  const ImVec2 min = ImGui::GetItemRectMin();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  float percent_width = 0.0F;
  if (props.showPercent && !props.indeterminate) {
    const std::string text = std::format("{:.0f} %", value * 100.0F);
    const detail::FittedText percent = detail::FitText(text, width);
    percent_width = percent.width + m.spacing;
    detail::DrawText(list, ImVec2(min.x + width - percent.width, min.y), theme.colors.textSecondary,
                     percent);
  }
  detail::DrawText(list, min, theme.colors.text,
                   detail::FitText(props.label, std::max(0.0F, width - percent_width)));
}

ImU32 FillColor(Tone tone, const Palette& c) {
  return tone == Tone::Neutral ? c.accent.fill : c.ForTone(tone).indicator;
}

void DrawTrack(const ProgressBarProps& props, float value, ImVec2 min, ImVec2 max) {
  const Theme& theme = CurrentTheme();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const float rounding = (max.y - min.y) * 0.5F;
  const ImU32 fill = FillColor(props.tone, theme.colors);
  detail::DrawBox(list, min, max, {.fill = theme.colors.track, .rounding = rounding});
  const float width = max.x - min.x;
  if (!props.indeterminate) {
    const float right = std::round(min.x + (width * value));
    if (right > min.x) {
      detail::DrawBox(list, min, ImVec2(right, max.y), {.fill = fill, .rounding = rounding});
    }
    return;
  }
  // The segment enters at the left and leaves at the right, clipped to the track.
  const float segment = width * kSegmentShare;
  const float left =
      std::round(min.x - segment + ((width + segment) * SweepPhase(theme.options.reducedMotion)));
  list.PushClipRect(min, max, true);
  detail::DrawBox(list, ImVec2(left, min.y), ImVec2(left + segment, max.y),
                  {.fill = fill, .rounding = rounding});
  list.PopClipRect();
}

}  // namespace

ProgressBarResult ProgressBar(const char* id, const ProgressBarProps& props) {
  const Theme& theme = CurrentTheme();
  const float value = std::clamp(props.value, 0.0F, 1.0F);
  const float height = std::max(1.0F, std::round(props.height * theme.options.scale));
  ImGui::PushID(id);
  ImGui::BeginGroup();
  const float width = std::max(ImGui::GetContentRegionAvail().x, 1.0F);
  if (!props.label.empty() || (props.showPercent && !props.indeterminate)) {
    LabelLine(props, value, width);
  }
  ImGui::Dummy(ImVec2(width, height));
  DrawTrack(props, value, ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
  ImGui::EndGroup();
  ImGui::PopID();
  return {.hovered = ImGui::IsItemHovered()};
}

}  // namespace demo::ui
