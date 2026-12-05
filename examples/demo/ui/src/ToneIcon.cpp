#include "ToneIcon.h"

#include <algorithm>
#include <cmath>

#include "Draw.h"

namespace demo::ui::detail {
namespace {

// A vertical bar and a dot: "i" with the dot on top, "!" with the dot below.
void DrawBarAndDot(ImDrawList& list, ImVec2 centre, float size, float stroke, bool dot_on_top,
                   ImU32 color) {
  const float sign = dot_on_top ? 1.0F : -1.0F;
  const ImVec2 bar_from(centre.x, centre.y - (sign * size * 0.04F));
  const ImVec2 bar_to(centre.x, centre.y + (sign * size * 0.24F));
  list.AddLine(bar_from, bar_to, color, stroke);
  list.AddCircleFilled(ImVec2(centre.x, centre.y - (sign * size * 0.22F)), stroke * 0.7F, color);
}

}  // namespace

void DrawToneIcon(ImDrawList& list, ImVec2 min, float size, Tone tone, ImU32 color) {
  const ImU32 faded = Faded(color);
  const float stroke = std::max(1.5F, std::round(size * 0.1F));
  const ImVec2 centre(min.x + (size * 0.5F), min.y + (size * 0.5F));
  list.AddCircle(centre, (size - stroke) * 0.5F, faded, 0, stroke);
  switch (tone) {
    case Tone::Success:
      DrawCheck(list, ImVec2(min.x + (size * 0.15F), min.y + (size * 0.15F)), size * 0.7F, color);
      break;
    case Tone::Warning:
      DrawBarAndDot(list, centre, size, stroke, false, faded);
      break;
    case Tone::Danger: {
      const float arm = size * 0.17F;
      list.AddLine(ImVec2(centre.x - arm, centre.y - arm), ImVec2(centre.x + arm, centre.y + arm),
                   faded, stroke);
      list.AddLine(ImVec2(centre.x - arm, centre.y + arm), ImVec2(centre.x + arm, centre.y - arm),
                   faded, stroke);
      break;
    }
    case Tone::Neutral:
    case Tone::Info:
      DrawBarAndDot(list, centre, size, stroke, true, faded);
      break;
  }
}

}  // namespace demo::ui::detail
