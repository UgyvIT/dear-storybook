#include "capture_region.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

#include <imgui.h>
#include <imgui_internal.h>

namespace dsb::harness {
namespace {

// Clamped before the conversion, which is undefined for floats out of int's range.
int ToPixel(float coordinate, int extent) {
  return static_cast<int>(std::clamp(coordinate, 0.0F, static_cast<float>(extent)));
}

}  // namespace

Rect CaptureRegion(const CanvasLayout& layout) {
  const Rect canvas{.x = 0, .y = 0, .width = layout.width, .height = layout.height};
  if (!layout.auto_size) {
    return canvas;
  }
  ImVec2 min(FLT_MAX, FLT_MAX);
  ImVec2 max(-FLT_MAX, -FLT_MAX);
  for (const ImGuiWindow* window : ImGui::GetCurrentContext()->Windows) {
    if (window->Active && !window->Hidden) {
      min = ImVec2(std::min(min.x, window->Pos.x), std::min(min.y, window->Pos.y));
      max = ImVec2(std::max(max.x, window->Pos.x + window->Size.x),
                   std::max(max.y, window->Pos.y + window->Size.y));
    }
  }
  if (min.x > max.x || min.y > max.y) {
    return {};
  }
  const int x0 = ToPixel(std::floor(min.x - layout.padding), layout.width);
  const int y0 = ToPixel(std::floor(min.y - layout.padding), layout.height);
  const int x1 = ToPixel(std::ceil(max.x + layout.padding), layout.width);
  const int y1 = ToPixel(std::ceil(max.y + layout.padding), layout.height);
  return {.x = x0, .y = y0, .width = x1 - x0, .height = y1 - y0};
}

}  // namespace dsb::harness
