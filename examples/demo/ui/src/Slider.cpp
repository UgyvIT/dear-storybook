#include "demo/ui/Slider.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>

#include <imgui.h>

#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

float Lowest(const SliderProps& props) {
  return std::min(props.min, props.max);
}

float Highest(const SliderProps& props) {
  return std::max(props.min, props.max);
}

// `value` in the range, on a multiple of the step counted from min.
float Snapped(float value, const SliderProps& props) {
  float snapped = std::clamp(value, Lowest(props), Highest(props));
  if (props.step > 0.0F) {
    snapped = props.min + (std::round((snapped - props.min) / props.step) * props.step);
  }
  return std::clamp(snapped, Lowest(props), Highest(props));
}

// Where `value` sits between min and max, from 0 to 1.
float Fraction(float value, const SliderProps& props) {
  const float span = props.max - props.min;
  return span == 0.0F ? 0.0F : std::clamp((value - props.min) / span, 0.0F, 1.0F);
}

// As many decimals as the step has, so stepped values print exactly; continuous values print
// whole numbers over wide ranges and two decimals over narrow ones.
int DecimalsFor(const SliderProps& props) {
  if (props.step <= 0.0F) {
    return Highest(props) - Lowest(props) > 10.0F ? 0 : 2;
  }
  constexpr int kMostDecimals = 3;
  float scaled = props.step;
  for (int decimals = 0; decimals < kMostDecimals; ++decimals) {
    if (std::abs(scaled - std::round(scaled)) < 1e-3F) {
      return decimals;
    }
    scaled *= 10.0F;
  }
  return kMostDecimals;
}

std::string FormatValue(float value, const SliderProps& props) {
  std::string text = std::format("{:.{}f}", value, DecimalsFor(props));
  if (!props.unit.empty()) {
    text.append(" ").append(props.unit);
  }
  return text;
}

// The line above the track: the label at the left, the value at the right.
void LabelLine(const SliderProps& props, float value, float width) {
  const Theme& theme = CurrentTheme();
  const Metrics& m = theme.metrics;
  const detail::ScopedFont font(theme.fonts.regular, m.type.small);
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                      ImVec2(ImGui::GetStyle().ItemSpacing.x, m.field.labelGap));
  ImGui::Dummy(ImVec2(width, ImGui::GetFontSize()));
  ImGui::PopStyleVar();
  const ImVec2 min = ImGui::GetItemRectMin();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  float value_width = 0.0F;
  if (props.showValue) {
    const std::string text = FormatValue(value, props);
    const detail::FittedText fitted = detail::FitText(text, width);
    value_width = fitted.width + m.spacing;
    detail::DrawText(list, ImVec2(min.x + width - fitted.width, min.y), theme.colors.textSecondary,
                     fitted);
  }
  const detail::ScopedFont label_font(theme.fonts.semibold, m.type.small);
  detail::DrawText(list, min, theme.colors.text,
                   detail::FitText(props.label, std::max(0.0F, width - value_width)));
}

struct ThumbState {
  bool hovered = false;
  bool active = false;
};

// The empty track, the part up to the thumb in the accent, and the thumb, ringed in the
// surface colour so it stands apart from the filled track.
void DrawTrack(ImVec2 min, ImVec2 max, float fraction, ThumbState state) {
  const Theme& theme = CurrentTheme();
  const Palette& c = theme.colors;
  const FieldMetrics& f = theme.metrics.field;
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const float radius = f.sliderThumb * 0.5F;
  const float left = min.x + radius;
  const float right = max.x - radius;
  const float centre_y = std::round((min.y + max.y) * 0.5F);
  const float top = std::round(centre_y - (f.sliderTrack * 0.5F));
  const float thumb_x = std::round(left + ((right - left) * fraction));
  const float rounding = f.sliderTrack * 0.5F;
  detail::DrawBox(list, ImVec2(left, top), ImVec2(right, top + f.sliderTrack),
                  {.fill = c.track, .rounding = rounding});
  detail::DrawBox(list, ImVec2(left, top), ImVec2(thumb_x, top + f.sliderTrack),
                  {.fill = c.accent.fill, .rounding = rounding});
  ImU32 fill = c.accent.fill;
  if (state.active) {
    fill = c.accent.fillActive;
  } else if (state.hovered) {
    fill = c.accent.fillHovered;
  }
  // The ring is the background colour at full strength even when disabled, so a dimmed thumb
  // still hides the track behind it.
  const float ring = 2.0F * theme.metrics.borderWidth;
  list.AddCircleFilled(ImVec2(thumb_x, centre_y), radius + ring, c.surface);
  list.AddCircleFilled(ImVec2(thumb_x, centre_y), radius, detail::Faded(fill));
}

}  // namespace

SliderResult Slider(const char* id, const SliderProps& props) {
  const Theme& theme = CurrentTheme();
  const float thumb = theme.metrics.field.sliderThumb;
  SliderResult result{.changed = false, .value = Snapped(props.value, props), .active = false};
  ImGui::PushID(id);
  ImGui::BeginDisabled(props.disabled);
  ImGui::BeginGroup();
  const float width = std::max(ImGui::GetContentRegionAvail().x, 2.0F * thumb);
  if (!props.label.empty() || props.showValue) {
    LabelLine(props, result.value, width);
  }
  ImGui::InvisibleButton("##track", ImVec2(width, thumb), ImGuiButtonFlags_EnableNav);
  const ThumbState state{.hovered = ImGui::IsItemHovered(), .active = ImGui::IsItemActive()};
  const ImVec2 min = ImGui::GetItemRectMin();
  const ImVec2 max = ImGui::GetItemRectMax();
  if (state.active) {
    // The thumb's centre follows the mouse along the track, which is inset by its radius.
    const float travel = std::max(width - thumb, 1.0F);
    const float fraction = (ImGui::GetIO().MousePos.x - (min.x + (thumb * 0.5F))) / travel;
    result.value = Snapped(props.min + (fraction * (props.max - props.min)), props);
    result.changed = result.value != props.value;
  }
  DrawTrack(min, max, Fraction(result.value, props), state);
  if (state.hovered || state.active) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  ImGui::EndGroup();
  ImGui::EndDisabled();
  ImGui::PopID();
  result.active = state.active;
  return result;
}

}  // namespace demo::ui
