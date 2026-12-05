#include "demo/ui/Tabs.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <string>
#include <vector>

#include <imgui.h>

#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

// The largest count a badge spells out; more shows as "99+".
constexpr int kBadgeMax = 99;

std::string BadgeText(int count) {
  return count > kBadgeMax ? std::format("{}+", kBadgeMax) : std::format("{}", count);
}

// The pill after a label, in caption type: its width, or 0 without a badge.
float BadgeWidth(int count) {
  if (count <= 0) {
    return 0.0F;
  }
  const Theme& theme = CurrentTheme();
  const detail::ScopedFont font(theme.fonts.semibold, theme.metrics.type.caption);
  const std::string text = BadgeText(count);
  const float height = ImGui::GetFontSize() + (2.0F * theme.metrics.borderWidth);
  return std::max(height, ImGui::CalcTextSize(text.c_str()).x + ImGui::GetFontSize());
}

// The room a tab's label and badge take, measured in the selected weight so that selecting a
// tab never moves its neighbours.
float NaturalWidth(const TabItem& tab) {
  const Theme& theme = CurrentTheme();
  const ControlMetrics& control = theme.metrics.ForSize(Size::Medium);
  float width = 2.0F * control.paddingX;
  {
    const detail::ScopedFont font(theme.fonts.semibold, control.fontSize);
    width += ImGui::CalcTextSize(tab.label.data(), tab.label.data() + tab.label.size()).x;
  }
  const float badge = BadgeWidth(tab.badge);
  return badge > 0.0F ? width + control.gap + badge : width;
}

// The widest a tab may be so that all of them fit `available`: the short tabs keep their width
// and the longest ones narrow to the same cap, so as few labels as possible are shortened.
float WidthCap(std::vector<float> widths, float available) {
  std::ranges::sort(widths);
  float remaining = available;
  auto left = static_cast<float>(widths.size());
  for (const float width : widths) {
    if (width * left > remaining) {
      return std::floor(remaining / left);
    }
    remaining -= width;
    left -= 1.0F;
  }
  return available;
}

// The width of each tab: their natural widths, shared out equally with `fill`, and capped when
// they do not fit the available width.
std::vector<float> TabWidths(const TabsProps& props, float available) {
  std::vector<float> widths;
  widths.reserve(props.tabs.size());
  float total = 0.0F;
  for (const TabItem& tab : props.tabs) {
    widths.push_back(NaturalWidth(tab));
    total += widths.back();
  }
  const auto count = static_cast<float>(widths.size());
  if (props.fill && count > 0.0F) {
    std::ranges::fill(widths, std::floor(available / count));
  } else if (total > available) {
    const float cap = WidthCap(widths, available);
    for (float& width : widths) {
      width = std::min(width, cap);
    }
  }
  return widths;
}

void DrawBadge(ImDrawList& list, int count, ImVec2 min, float width) {
  const Theme& theme = CurrentTheme();
  const Palette& c = theme.colors;
  const detail::ScopedFont font(theme.fonts.semibold, theme.metrics.type.caption);
  const std::string text = BadgeText(count);
  const float height = ImGui::GetFontSize() + (2.0F * theme.metrics.borderWidth);
  list.AddRectFilled(min, ImVec2(min.x + width, min.y + height), detail::Faded(c.track),
                     height * 0.5F);
  const float text_width = ImGui::CalcTextSize(text.c_str()).x;
  detail::DrawText(
      list,
      ImVec2(std::round(min.x + ((width - text_width) * 0.5F)), min.y + theme.metrics.borderWidth),
      c.text, {.shown = text, .truncated = false, .width = text_width});
}

struct TabState {
  bool selected = false;
  bool hovered = false;
};

// The fill, the label (shortened to the room there is) and the badge of one tab.
void DrawTab(const TabItem& tab, ImVec2 min, ImVec2 max, TabState state) {
  const Theme& theme = CurrentTheme();
  const Palette& c = theme.colors;
  const ControlMetrics& control = theme.metrics.ForSize(Size::Medium);
  ImDrawList& list = *ImGui::GetWindowDrawList();
  if (state.selected || state.hovered) {
    // The quiet tints of the text over the surface: they show on every scheme's surface.
    list.AddRectFilled(min, max, detail::Faded(state.selected ? c.subtleActive : c.subtleHovered),
                       theme.metrics.ForSize(Size::Small).rounding, ImDrawFlags_RoundTop);
  }
  const float badge = BadgeWidth(tab.badge);
  const float badge_room = badge > 0.0F ? control.gap + badge : 0.0F;
  const float room = std::max(0.0F, max.x - min.x - (2.0F * control.paddingX) - badge_room);
  const detail::ScopedFont font(state.selected ? theme.fonts.semibold : theme.fonts.regular,
                                control.fontSize);
  const detail::FittedText label = detail::FitText(tab.label, room);
  const float content = label.width + badge_room;
  const float left = std::round(min.x + ((max.x - min.x - content) * 0.5F));
  const float centre_y = (min.y + max.y) * 0.5F;
  const bool strong = state.selected || state.hovered;
  detail::DrawText(list, ImVec2(left, std::floor(centre_y - (ImGui::GetFontSize() * 0.5F))),
                   strong ? c.text : c.textSecondary, label);
  if (badge > 0.0F) {
    const float badge_height =
        (theme.metrics.type.caption * theme.options.scale) + (2.0F * theme.metrics.borderWidth);
    DrawBadge(
        list, tab.badge,
        ImVec2(left + label.width + control.gap, std::round(centre_y - (badge_height * 0.5F))),
        badge);
  }
  if (label.truncated && state.hovered) {
    ImGui::SetTooltip("%.*s", static_cast<int>(tab.label.size()), tab.label.data());
  }
}

}  // namespace

TabsResult Tabs(const char* id, const TabsProps& props) {
  const Theme& theme = CurrentTheme();
  const float height = theme.metrics.ForSize(Size::Medium).height;
  const float available = std::max(ImGui::GetContentRegionAvail().x, 1.0F);
  const std::vector<float> widths = TabWidths(props, available);
  float total = 0.0F;
  for (const float width : widths) {
    total += width;
  }
  const float row = std::max(total, available);
  ImGui::PushID(id);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  // The line under the row first: the selected tab's fill covers it, joining the view below.
  ImGui::GetWindowDrawList()->AddRectFilled(
      ImVec2(origin.x, origin.y + height - theme.metrics.borderWidth),
      ImVec2(origin.x + row, origin.y + height), detail::Faded(theme.colors.border));
  TabsResult result{.active = props.active};
  float x = origin.x;
  for (std::size_t i = 0; i < props.tabs.size(); ++i) {
    const TabItem& tab = props.tabs[i];
    const int index = static_cast<int>(i);
    const ImVec2 min(x, origin.y);
    const ImVec2 max(x + widths[i], origin.y + height);
    ImGui::PushID(index);
    ImGui::BeginDisabled(tab.disabled);
    ImGui::SetCursorScreenPos(min);
    const bool clicked =
        ImGui::InvisibleButton("##tab", ImVec2(widths[i], height), ImGuiButtonFlags_EnableNav);
    const bool hovered = ImGui::IsItemHovered();
    DrawTab(tab, min, max, {.selected = index == props.active, .hovered = hovered});
    ImGui::EndDisabled();
    ImGui::PopID();
    if (hovered) {
      result.hovered = index;
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    if (clicked && index != props.active) {
      result.changed = true;
      result.active = index;
    }
    x += widths[i];
  }
  // One item over the whole row, so it takes its place in the layout.
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(row, height));
  ImGui::PopID();
  return result;
}

}  // namespace demo::ui
