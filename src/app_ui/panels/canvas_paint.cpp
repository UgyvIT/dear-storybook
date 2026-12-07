#include "panels/canvas_paint.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string_view>
#include <utility>

#include <imgui.h>

#include "theme/color.h"
#include "widgets/key_hint.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr float kCheckerSize = 8.0F;
constexpr float kCaptionGap = 6.0F;
// The shadow: rings growing outwards, each fainter, shifted down a little like a light above.
constexpr std::array<float, 4> kShadowAlpha{0.30F, 0.18F, 0.10F, 0.05F};

void PaintShadow(ImDrawList& list, const Tokens& tokens, ImVec2 min, ImVec2 max) {
  const ImVec4& shadow = tokens.colors->shadow;
  for (std::size_t ring = 0; ring < kShadowAlpha.size(); ++ring) {
    const float spread = tokens.Px(static_cast<float>(ring + 1) * 2.0F);
    const float drop = tokens.Px(2.0F);
    list.AddRectFilled(ImVec2(min.x - spread, min.y - spread + drop),
                       ImVec2(max.x + spread, max.y + spread + drop),
                       ToU32(WithAlpha(shadow, shadow.w * kShadowAlpha.at(ring))), spread);
  }
}

// The cells from `from` to `to` (screen pixels) of a grid of `cell` starting at `origin`.
std::pair<int, int> CellsBetween(float origin, float from, float to, float cell) {
  return {std::max(static_cast<int>(std::floor((from - origin) / cell)), 0),
          static_cast<int>(std::ceil((to - origin) / cell))};
}

void PaintCheckerboard(ImDrawList& list, const Tokens& tokens, ImVec2 min, ImVec2 max) {
  const float cell = tokens.Px(kCheckerSize);
  list.AddRectFilled(min, max, ToU32(tokens.colors->checker_a));
  list.PushClipRect(min, max, true);
  // Only the cells the canvas shows (the clip rect is now the story within the canvas): over
  // the whole story they grow with the square of the zoom, past what 16-bit indices reach.
  const ImU32 dark = ToU32(tokens.colors->checker_b);
  const auto [first_row, rows] =
      CellsBetween(min.y, list.GetClipRectMin().y, list.GetClipRectMax().y, cell);
  const auto [first_column, columns] =
      CellsBetween(min.x, list.GetClipRectMin().x, list.GetClipRectMax().x, cell);
  for (int row = first_row; row < rows; ++row) {
    // The dark cells are those whose row and column differ in parity.
    for (int column = first_column + ((row + first_column + 1) % 2); column < columns;
         column += 2) {
      const ImVec2 cell_min(min.x + (static_cast<float>(column) * cell),
                            min.y + (static_cast<float>(row) * cell));
      list.AddRectFilled(cell_min, ImVec2(cell_min.x + cell, cell_min.y + cell), dark);
    }
  }
  list.PopClipRect();
}

// Each texel covers `magnification` screen pixels. Up to 1 linear sampling is exact or a
// clean downscale; beyond it (zoomed past the densest rendering) nearest-neighbour keeps
// every texel a crisp square, for inspecting pixels.
void PaintImage(ImDrawList& list, const CanvasTexture& texture, ImVec2 min, ImVec2 max,
                float magnification) {
  const ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
  constexpr float kTolerance = 1.01F;
  const bool nearest =
      magnification > kTolerance && platform.DrawCallback_SetSamplerNearest != nullptr;
  if (nearest) {
    list.AddCallback(platform.DrawCallback_SetSamplerNearest, nullptr);
  }
  list.AddImage(texture.Ref(), min, max);
  if (nearest && platform.DrawCallback_SetSamplerLinear != nullptr) {
    list.AddCallback(platform.DrawCallback_SetSamplerLinear, nullptr);
  }
}

}  // namespace

void PaintSurround(ImDrawList& list, const Tokens& tokens, const CanvasArea& area) {
  list.AddRectFilled(area.min, area.max, ToU32(tokens.colors->bg_sunken));
}

void PaintStory(ImDrawList& list, const Tokens& tokens, const CanvasTexture& texture,
                const CanvasLayout& layout, const FrameLook& look) {
  const ImVec2 min = layout.transform.origin;
  const ImVec2 max = layout.Max();
  if (look.frame) {
    PaintShadow(list, tokens, min, max);
  }
  if (look.checkerboard) {
    PaintCheckerboard(list, tokens, min, max);
  }
  PaintImage(list, texture, min, max, layout.size.x / texture.Size().x);
  if (look.frame || look.focused) {
    const float line = tokens.Px(1.0F);
    const ImVec4& color = look.focused ? tokens.colors->accent : tokens.colors->border_strong;
    list.AddRect(ImVec2(min.x - line, min.y - line), ImVec2(max.x + line, max.y + line),
                 ToU32(color), 0.0F, line);
  }
}

void PaintCaption(ImDrawList& list, const Tokens& tokens, const CanvasLayout& layout,
                  std::string_view caption, bool focused) {
  const FontScope font(tokens.fonts.regular, type_size::kCaption);
  const float height = ImGui::GetFontSize();
  const float top = layout.transform.origin.y - tokens.Px(kCaptionGap) - height;
  list.AddText(ImVec2(layout.transform.origin.x, top), ToU32(tokens.colors->text_muted),
               caption.data(), caption.data() + caption.size());
  if (!focused) {
    return;
  }
  if (tokens.touch) {
    // A finger has no Escape key: a tap beside the story gives the input back.
    constexpr std::string_view kTapBeside = "Tap beside to release";
    const float width =
        ImGui::CalcTextSize(kTapBeside.data(), kTapBeside.data() + kTapBeside.size()).x;
    list.AddText(ImVec2(layout.Max().x - width, top), ToU32(tokens.colors->text_secondary),
                 kTapBeside.data(), kTapBeside.data() + kTapBeside.size());
    return;
  }
  constexpr std::string_view kRelease = "to release";
  const ImVec2 keys = KeyHintSize(tokens, "Esc");
  const float text = ImGui::CalcTextSize(kRelease.data(), kRelease.data() + kRelease.size()).x;
  const float right = layout.Max().x;
  const float x = right - text - tokens.Px(4.0F) - keys.x;
  DrawKeyHint(list, ImVec2(x, top + std::floor((height - keys.y) * 0.5F)), tokens, "Esc");
  list.AddText(ImVec2(right - text, top), ToU32(tokens.colors->text_secondary), kRelease.data(),
               kRelease.data() + kRelease.size());
}

}  // namespace dsb::app_ui
