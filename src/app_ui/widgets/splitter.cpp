#include "widgets/splitter.h"

#include <algorithm>
#include <cmath>

#include <imgui.h>

#include "dsb/controls/touch_claim.h"

#include "theme/color.h"

namespace dsb::app_ui {
namespace {

constexpr float kGrip = 6.0F;

}  // namespace

bool Splitter(const Tokens& tokens, const char* id, SplitAxis axis, float& size,
              const SplitRange& range, float length) {
  const bool vertical = axis == SplitAxis::kVertical;
  const ImVec2 avail = ImGui::GetContentRegionAvail();
  const float rest = vertical ? avail.y : avail.x;
  const float span = length > 0.0F ? length : rest;
  const float grip = tokens.Px(kGrip);
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const ImVec2 extent = vertical ? ImVec2(grip, span) : ImVec2(span, grip);
  ImGui::InvisibleButton(id, extent);
  controls::ClaimTouchDrag();  // a finger on the grip resizes
  const bool hovered = ImGui::IsItemHovered();
  const bool active = ImGui::IsItemActive();
  if (hovered || active) {
    ImGui::SetMouseCursor(vertical ? ImGuiMouseCursor_ResizeEW : ImGuiMouseCursor_ResizeNS);
  }

  bool changed = false;
  if (active) {
    const ImVec2 delta = ImGui::GetIO().MouseDelta;
    const float resized = std::clamp(size + (vertical ? delta.x : delta.y), range.min, range.max);
    changed = resized != size;
    size = resized;
  }

  const Palette& p = *tokens.colors;
  const ImU32 color = ToU32(hovered || active ? p.accent : p.border_subtle);
  const float line = tokens.Px(hovered || active ? 2.0F : 1.0F);
  const float centre = std::floor(((vertical ? extent.x : extent.y) - line) * 0.5F);
  const ImVec2 a = vertical ? ImVec2(min.x + centre, min.y) : ImVec2(min.x, min.y + centre);
  const ImVec2 b = vertical ? ImVec2(a.x + line, min.y + span) : ImVec2(min.x + span, a.y + line);
  ImGui::GetWindowDrawList()->AddRectFilled(a, b, color);
  return changed;
}

}  // namespace dsb::app_ui
