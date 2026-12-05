#include "control_icons.h"

#include <array>
#include <numbers>

#include <imgui_internal.h>

namespace dsb::controls {
namespace {

constexpr float kStroke = 1.5F;
constexpr float kGlyphShare = 0.5F;  // of the button the glyph covers
constexpr float kDotRadius = 1.25F;
constexpr int kArcSegments = 12;

void DrawReset(ImDrawList& draw, ImVec2 centre, float glyph, ImU32 colour) {
  const float radius = glyph * 0.5F;
  constexpr float kPi = std::numbers::pi_v<float>;
  // Clockwise in screen space from the top round to the left, leaving the top-left open.
  draw.PathArcTo(centre, radius, -0.5F * kPi, kPi, kArcSegments);
  draw.PathStroke(colour, kStroke);
  const float head = radius * 0.6F;
  const ImVec2 tip(centre.x - head, centre.y - radius);
  draw.AddTriangleFilled(tip, ImVec2(centre.x + (head * 0.4F), centre.y - radius - head),
                         ImVec2(centre.x + (head * 0.4F), centre.y - radius + head), colour);
}

void DrawCross(ImDrawList& draw, ImVec2 centre, float glyph, ImU32 colour) {
  const float half = glyph * 0.4F;
  draw.AddLine(ImVec2(centre.x - half, centre.y - half), ImVec2(centre.x + half, centre.y + half),
               colour, kStroke);
  draw.AddLine(ImVec2(centre.x - half, centre.y + half), ImVec2(centre.x + half, centre.y - half),
               colour, kStroke);
}

void DrawPlus(ImDrawList& draw, ImVec2 centre, float glyph, ImU32 colour) {
  const float half = glyph * 0.5F;
  draw.AddLine(ImVec2(centre.x - half, centre.y), ImVec2(centre.x + half, centre.y), colour,
               kStroke);
  draw.AddLine(ImVec2(centre.x, centre.y - half), ImVec2(centre.x, centre.y + half), colour,
               kStroke);
}

void DrawGrip(ImDrawList& draw, ImVec2 centre, float glyph, ImU32 colour) {
  const float dx = glyph * 0.2F;
  const float dy = glyph * 0.35F;
  for (const float x : std::array{-dx, dx}) {
    for (const float y : std::array{-dy, 0.0F, dy}) {
      draw.AddCircleFilled(ImVec2(centre.x + x, centre.y + y), kDotRadius, colour);
    }
  }
}

}  // namespace

void DrawIcon(ImDrawList& draw, Icon icon, ImVec2 centre, float size, ImU32 colour) {
  const float glyph = size * kGlyphShare;
  switch (icon) {
    case Icon::kReset:
      DrawReset(draw, centre, glyph, colour);
      break;
    case Icon::kRemove:
      DrawCross(draw, centre, glyph, colour);
      break;
    case Icon::kAdd:
      DrawPlus(draw, centre, glyph, colour);
      break;
    case Icon::kGrip:
      DrawGrip(draw, centre, glyph, colour);
      break;
  }
}

float IconButtonSize() {
  return ImGui::GetFrameHeight();
}

bool IconButton(const char* id, Icon icon, const char* tooltip) {
  const float size = IconButtonSize();
  const bool pressed = ImGui::InvisibleButton(id, ImVec2(size, size), ImGuiButtonFlags_EnableNav);
  const ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
  const bool hovered = ImGui::IsItemHovered();
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  if (hovered || ImGui::IsItemActive()) {
    const ImGuiCol fill = ImGui::IsItemActive() ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered;
    draw.AddRectFilled(rect.Min, rect.Max, ImGui::GetColorU32(fill),
                       ImGui::GetStyle().FrameRounding);
  }
  const ImGuiCol ink = hovered ? ImGuiCol_Text : ImGuiCol_TextDisabled;
  DrawIcon(draw, icon, rect.GetCenter(), size, ImGui::GetColorU32(ink));
  ImGui::RenderNavCursor(rect, ImGui::GetItemID());
  ImGui::SetItemTooltip("%s", tooltip);
  return pressed;
}

}  // namespace dsb::controls
