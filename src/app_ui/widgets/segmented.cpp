#include "widgets/segmented.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>

#include "theme/color.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr float kSegmentPadding = 10.0F;
constexpr float kInset = 2.0F;

float SegmentWidth(const Tokens& tokens, const std::string& label) {
  return std::round(ImGui::CalcTextSize(label.c_str()).x + (2.0F * tokens.Px(kSegmentPadding)));
}

// One segment `width` pixels wide; returns whether it was clicked.
bool Segment(const Tokens& tokens, const std::string& label, bool selected, float height,
             float width) {
  const Palette& p = *tokens.colors;
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const bool clicked =
      ImGui::InvisibleButton(label.c_str(), ImVec2(width, height), ImGuiButtonFlags_EnableNav);
  const bool hovered = ImGui::IsItemHovered();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  if (selected) {
    const float inset = tokens.Px(kInset);
    const ImVec2 a(min.x + inset, min.y + inset);
    const ImVec2 b(min.x + width - inset, min.y + height - inset);
    const float rounding = tokens.Px(metrics::kRadiusControl) - 1.0F;
    list.AddRectFilled(a, b, ToU32(p.bg_raised), rounding);
    list.AddRect(a, b, ToU32(p.border_subtle), rounding, tokens.Px(1.0F));
  }
  const ImVec4& color = (selected || hovered) ? p.text_primary : p.text_secondary;
  const ImVec2 text = ImGui::CalcTextSize(label.c_str());
  list.AddText(ImVec2(std::round(min.x + ((width - text.x) * 0.5F)),
                      std::round(min.y + ((height - text.y) * 0.5F))),
               ToU32(color), label.c_str());
  return clicked;
}

}  // namespace

float SegmentedWidth(const Tokens& tokens, std::span<const std::string> labels) {
  float width = 0.0F;
  for (const std::string& label : labels) {
    width += SegmentWidth(tokens, label);
  }
  return width;
}

bool Segmented(const Tokens& tokens, const char* id, std::span<const std::string> labels,
               int& selected, float width) {
  const IdScope scope(id);
  const float height = std::round(ImGui::GetFrameHeight());
  std::vector<float> widths;
  widths.reserve(labels.size());
  for (const std::string& label : labels) {
    widths.push_back(SegmentWidth(tokens, label));
  }
  const float natural = SegmentedWidth(tokens, labels);
  if (!labels.empty() && width > natural) {
    const auto count = static_cast<float>(labels.size());
    const float equal = std::floor(width / count);
    const float extra = std::floor((width - natural) / count);
    const bool even = std::ranges::max(widths) <= equal;
    for (float& segment : widths) {
      segment = even ? equal : segment + extra;
    }
  }
  width = std::accumulate(widths.begin(), widths.end(), 0.0F);
  const ImVec2 min = ImGui::GetCursorScreenPos();
  ImGui::GetWindowDrawList()->AddRectFilled(min, ImVec2(min.x + width, min.y + height),
                                            ToU32(tokens.colors->bg_sunken),
                                            tokens.Px(metrics::kRadiusControl));
  // Segments touch; the line below keeps the usual gap.
  const StyleScope spacing(ImGuiStyleVar_ItemSpacing,
                           ImVec2(0.0F, ImGui::GetStyle().ItemSpacing.y));
  bool changed = false;
  for (int index = 0; std::cmp_less(index, labels.size()); ++index) {
    if (index > 0) {
      ImGui::SameLine();
    }
    const IdScope segment(index);
    const auto at = static_cast<std::size_t>(index);
    if (Segment(tokens, labels[at], index == selected, height, widths[at]) && index != selected) {
      selected = index;
      changed = true;
    }
  }
  return changed;
}

}  // namespace dsb::app_ui
