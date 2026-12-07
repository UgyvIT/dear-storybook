#include "Draw.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string_view>
#include <vector>

namespace demo::ui::detail {
namespace {

// U+2026 HORIZONTAL ELLIPSIS in UTF-8.
constexpr std::string_view kEllipsis = "\xE2\x80\xA6";

constexpr float kSpinnerSweep = 1.5F * std::numbers::pi_v<float>;  // three quarters
constexpr double kSpinnerTurnsPerSecond = 1.0;
constexpr float kSpinnerTrackOpacity = 0.25F;

bool Visible(ImU32 color) {
  return ((color >> IM_COL32_A_SHIFT) & 0xFFU) != 0U;
}

float TextWidth(std::string_view text) {
  return ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;
}

}  // namespace

ImU32 Faded(ImU32 color, float opacity) {
  return ImGui::GetColorU32(color, opacity);
}

void DrawBox(ImDrawList& list, ImVec2 min, ImVec2 max, const BoxStyle& style) {
  // On whole pixels, so fills and outlines have crisp edges wherever the layout put the box.
  const ImVec2 from(std::round(min.x), std::round(min.y));
  const ImVec2 to(std::round(max.x), std::round(max.y));
  if (Visible(style.fill)) {
    list.AddRectFilled(from, to, Faded(style.fill), style.rounding);
  }
  if (Visible(style.border) && style.borderWidth > 0.0F) {
    // AddRect already strokes half a pixel inside the box, which keeps a 1 px outline on one
    // row of pixels; a wider outline is inset by the rest of its half width.
    const float inset = std::max(0.0F, (style.borderWidth - 1.0F) * 0.5F);
    list.AddRect(ImVec2(from.x + inset, from.y + inset), ImVec2(to.x - inset, to.y - inset),
                 Faded(style.border), std::max(0.0F, style.rounding - inset), style.borderWidth);
  }
}

FittedText FitText(std::string_view text, float max_width) {
  const float width = TextWidth(text);
  if (width <= max_width) {
    return {.shown = text, .truncated = false, .width = width};
  }
  const float ellipsis_width = TextWidth(kEllipsis);
  if (ellipsis_width > max_width) {
    return {};  // not even the ellipsis fits
  }
  const char* const begin = text.data();
  const char* remaining = begin;
  ImFont* font = ImGui::GetFont();
  // Stops before the first character that would cross the width, on a character boundary.
  font->CalcTextSizeA(ImGui::GetFontSize(), max_width - ellipsis_width, 0.0F, begin,
                      begin + text.size(), &remaining);
  std::string_view shown(begin, static_cast<std::size_t>(remaining - begin));
  while (!shown.empty() && shown.back() == ' ') {
    shown.remove_suffix(1);
  }
  return {.shown = shown, .truncated = true, .width = TextWidth(shown) + ellipsis_width};
}

std::vector<std::string_view> WrapLines(std::string_view text, float width) {
  std::vector<std::string_view> lines;
  ImFont* font = ImGui::GetFont();
  const float size = ImGui::GetFontSize();
  const char* cursor = text.data();
  const char* const end = text.data() + text.size();
  while (cursor < end) {
    const char* line_end = font->CalcWordWrapPosition(size, cursor, end, std::max(width, 1.0F));
    if (line_end == cursor && *cursor != '\n') {
      // A character wider than the line still takes one, all of its UTF-8 bytes. (Dear ImGui
      // takes it itself these days; this is for a version that does not.)
      do {
        ++line_end;
      } while (line_end < end && (static_cast<unsigned char>(*line_end) & 0xC0U) == 0x80U);
    }
    std::string_view line(cursor, static_cast<std::size_t>(line_end - cursor));
    while (!line.empty() && line.back() == ' ') {
      line.remove_suffix(1);
    }
    lines.push_back(line);
    cursor = line_end;
    // The blanks the line broke at and the one line break that ended it: a further break is a
    // blank line of its own, as between two paragraphs.
    bool broken = false;
    while (cursor < end && (*cursor == ' ' || (*cursor == '\n' && !broken))) {
      broken = broken || *cursor == '\n';
      ++cursor;
    }
  }
  return lines;
}

void DrawText(ImDrawList& list, ImVec2 position, ImU32 color, const FittedText& text) {
  ImFont* font = ImGui::GetFont();
  const float size = ImGui::GetFontSize();
  const ImU32 faded = Faded(color);
  const std::string_view shown = text.shown;
  list.AddText(font, size, position, faded, shown.data(), shown.data() + shown.size());
  if (text.truncated) {
    const ImVec2 after(position.x + TextWidth(shown), position.y);
    list.AddText(font, size, after, faded, kEllipsis.data(), kEllipsis.data() + kEllipsis.size());
  }
}

void DrawSpinner(ImDrawList& list, ImVec2 centre, float radius, ImU32 color, bool still) {
  const double turns = still ? 0.0 : std::fmod(ImGui::GetTime() * kSpinnerTurnsPerSecond, 1.0);
  const float start = static_cast<float>(turns) * 2.0F * std::numbers::pi_v<float>;
  const float thickness = std::max(1.5F, std::round(radius * 0.3F));
  const float path_radius = radius - (thickness * 0.5F);
  list.AddCircle(centre, path_radius, Faded(color, kSpinnerTrackOpacity), 0, thickness);
  list.PathArcTo(centre, path_radius, start, start + kSpinnerSweep);
  list.PathStroke(Faded(color), thickness);
}

// Marks are drawn rather than taken from a font, so they need no icon font and scale with the
// theme; strokes stay at least 1.5 px so they survive small sizes.
void DrawCheck(ImDrawList& list, ImVec2 min, float size, ImU32 color) {
  const float stroke = std::max(1.5F, std::round(size * 0.125F));
  const auto at = [&](float x, float y) { return ImVec2(min.x + (x * size), min.y + (y * size)); };
  const std::array points{at(0.26F, 0.52F), at(0.43F, 0.69F), at(0.75F, 0.35F)};
  list.AddPolyline(points.data(), static_cast<int>(points.size()), Faded(color), stroke);
}

void DrawChevron(ImDrawList& list, ImVec2 centre, float size, ImU32 color,
                 ChevronDirection direction) {
  const float stroke = std::max(1.5F, std::round(size * 0.15F));
  const float half = size * 0.5F;
  // The tip, then the two ends, for a chevron pointing down; turned for the other directions.
  std::array points{ImVec2(-half, -half * 0.5F), ImVec2(0.0F, half * 0.5F),
                    ImVec2(half, -half * 0.5F)};
  for (ImVec2& point : points) {
    const ImVec2 offset = point;
    if (direction == ChevronDirection::Left) {
      point = ImVec2(-offset.y, offset.x);
    } else if (direction == ChevronDirection::Right) {
      point = ImVec2(offset.y, offset.x);
    }
    point = ImVec2(centre.x + point.x, centre.y + point.y);
  }
  list.AddPolyline(points.data(), static_cast<int>(points.size()), Faded(color), stroke);
}

float CentredTextTop(float top, float height) {
  return std::floor(top + ((height - ImGui::GetFontSize()) * 0.5F));
}

}  // namespace demo::ui::detail
