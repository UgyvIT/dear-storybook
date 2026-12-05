#include "panels/canvas_overlays.h"

#include <cmath>
#include <string>
#include <vector>

#include "canvas_rulers.h"
#include "theme/color.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr float kMinLabelGap = 56.0F;
constexpr float kMinTickGap = 8.0F;
constexpr float kMajorTick = 8.0F;
constexpr float kMinorTick = 4.0F;
constexpr float kLabelSize = 10.0F;
constexpr float kGridStep = 8.0F;
constexpr float kMinGridGap = 6.0F;
constexpr float kGridAlpha = 0.07F;

// Turns the vertices from `first` on by -90 degrees around `pivot`: text that reads upwards,
// for the left ruler.
void RotateLeft(ImDrawList& list, int first, ImVec2 pivot) {
  for (int index = first; index < list.VtxBuffer.Size; ++index) {
    ImVec2& pos = list.VtxBuffer[index].pos;
    const ImVec2 offset(pos.x - pivot.x, pos.y - pivot.y);
    pos = ImVec2(pivot.x + offset.y, pivot.y - offset.x);
  }
}

// One ruler strip and the image's span along it (screen origin and length).
struct Ruler {
  ImVec2 min{};
  ImVec2 max{};
  bool vertical = false;
  float origin = 0.0F;
  float extent = 0.0F;
};

void PaintRuler(ImDrawList& list, const Tokens& tokens, const Ruler& ruler, float zoom) {
  const float origin = ruler.origin;
  const float extent = ruler.extent;
  const Palette& p = *tokens.colors;
  list.AddRectFilled(ruler.min, ruler.max, ToU32(p.ruler_bg));
  const float from = ruler.vertical ? ruler.min.y : ruler.min.x;
  const float to = ruler.vertical ? ruler.max.y : ruler.max.x;
  const float edge = ruler.vertical ? ruler.max.x : ruler.max.y;
  // The image's extent, shaded, so the rulers say where the story starts and ends.
  const ImVec2 band_min =
      ruler.vertical ? ImVec2(ruler.min.x, origin) : ImVec2(origin, ruler.min.y);
  const ImVec2 band_max =
      ruler.vertical ? ImVec2(ruler.max.x, origin + extent) : ImVec2(origin + extent, ruler.max.y);
  list.AddRectFilled(band_min, band_max, ToU32(p.bg_hover));
  const RulerScale scale = ChooseRulerScale(zoom, tokens.Px(kMinLabelGap), tokens.Px(kMinTickGap));
  const ImU32 tick_color = ToU32(p.ruler_tick);
  const ImU32 text_color = ToU32(p.ruler_text);
  const FontScope font(tokens.fonts.regular, kLabelSize);
  for (const RulerTick& tick : RulerTicks(origin, zoom, from, to, scale)) {
    const float at = std::floor(tick.screen) + 0.5F;
    const float length = tokens.Px(tick.major ? kMajorTick : kMinorTick);
    if (ruler.vertical) {
      list.AddLine(ImVec2(edge - length, at), ImVec2(edge, at), tick_color);
    } else {
      list.AddLine(ImVec2(at, edge - length), ImVec2(at, edge), tick_color);
    }
    if (!tick.major) {
      continue;
    }
    const std::string label = std::to_string(tick.value);
    const int first = list.VtxBuffer.Size;
    const ImVec2 text_pos = ruler.vertical
                                ? ImVec2(ruler.min.x + tokens.Px(2.0F), at - tokens.Px(2.0F))
                                : ImVec2(at + tokens.Px(3.0F), ruler.min.y + tokens.Px(2.0F));
    list.AddText(text_pos, text_color, label.c_str());
    if (ruler.vertical) {
      RotateLeft(list, first, text_pos);
    }
  }
}

}  // namespace

CanvasArea InsideRulers(const CanvasArea& area, const Tokens& tokens) {
  const float size = tokens.Px(kRulerSize);
  return {.min = ImVec2(area.min.x + size, area.min.y + size), .max = area.max};
}

void PaintRulers(ImDrawList& list, const Tokens& tokens, const CanvasArea& area,
                 const CanvasLayout& layout) {
  const float size = tokens.Px(kRulerSize);
  const ImVec2 corner(area.min.x + size, area.min.y + size);
  const float zoom = layout.transform.zoom;
  PaintRuler(list, tokens,
             {.min = ImVec2(corner.x, area.min.y),
              .max = ImVec2(area.max.x, corner.y),
              .vertical = false,
              .origin = layout.transform.origin.x,
              .extent = layout.size.x},
             zoom);
  PaintRuler(list, tokens,
             {.min = ImVec2(area.min.x, corner.y),
              .max = ImVec2(corner.x, area.max.y),
              .vertical = true,
              .origin = layout.transform.origin.y,
              .extent = layout.size.y},
             zoom);
  list.AddRectFilled(area.min, corner, ToU32(tokens.colors->ruler_bg));
  const ImU32 line = ToU32(tokens.colors->border_subtle);
  list.AddLine(ImVec2(area.min.x, corner.y - 0.5F), ImVec2(area.max.x, corner.y - 0.5F), line);
  list.AddLine(ImVec2(corner.x - 0.5F, area.min.y), ImVec2(corner.x - 0.5F, area.max.y), line);
}

void PaintGrid(ImDrawList& list, const Tokens& tokens, const CanvasLayout& layout) {
  const float gap = kGridStep * layout.transform.zoom;
  if (gap < tokens.Px(kMinGridGap)) {
    return;
  }
  const ImVec2 min = layout.transform.origin;
  const ImVec2 max = layout.Max();
  const ImU32 color = ToU32(WithAlpha(tokens.colors->text_primary, kGridAlpha));
  const auto columns = static_cast<int>((max.x - min.x) / gap);
  const auto rows = static_cast<int>((max.y - min.y) / gap);
  for (int column = 1; column <= columns; ++column) {
    const float x = std::floor(min.x + (static_cast<float>(column) * gap)) + 0.5F;
    list.AddLine(ImVec2(x, min.y), ImVec2(x, max.y), color);
  }
  for (int row = 1; row <= rows; ++row) {
    const float y = std::floor(min.y + (static_cast<float>(row) * gap)) + 0.5F;
    list.AddLine(ImVec2(min.x, y), ImVec2(max.x, y), color);
  }
}

}  // namespace dsb::app_ui
