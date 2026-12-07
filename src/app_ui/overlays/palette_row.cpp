#include "overlays/palette_row.h"

#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "dsb/assets/icons.h"

#include "theme/color.h"
#include "widgets/key_hint.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

// Unscaled pixels.
constexpr float kRowHeight = 34.0F;
constexpr float kInset = 10.0F;
constexpr float kIconGap = 10.0F;
constexpr float kDetailGap = 16.0F;

struct RowRect {
  ImVec2 min;
  ImVec2 max;
};

float CentredY(const RowRect& row, float height) {
  return std::round(row.min.y + ((row.max.y - row.min.y - height) * 0.5F));
}

// The title from `x`, clipped before `end`: matched characters in the bold face, the rest in
// the regular one, so the match reads without a colour.
void DrawTitle(ImDrawList& list, const Tokens& tokens, const RowRect& row, float x, float end,
               std::string_view title, const FuzzyMatch& match, const ImVec4& color) {
  std::vector<bool> lit(title.size(), false);
  for (const std::size_t position : match.positions) {
    if (position < title.size()) {
      lit[position] = true;
    }
  }
  const float y = CentredY(row, tokens.Px(type_size::kBody));
  list.PushClipRect(ImVec2(x, row.min.y), ImVec2(end, row.max.y), true);
  std::size_t start = 0;
  while (start < title.size()) {
    std::size_t stop = start + 1;
    while (stop < title.size() && lit[stop] == lit[start]) {
      ++stop;
    }
    const FontScope font(lit[start] ? tokens.fonts.semibold : tokens.fonts.regular,
                         type_size::kBody);
    const char* first = title.data() + start;
    const char* last = title.data() + stop;
    list.AddText(ImVec2(x, y), ToU32(lit[start] ? tokens.colors->text_primary : color), first,
                 last);
    x += ImGui::CalcTextSize(first, last).x;
    start = stop;
  }
  list.PopClipRect();
}

// The shortcut as a key cap, or the category in muted text, right-aligned; returns where it
// starts, so the title stops before it.
float DrawDetail(ImDrawList& list, const Tokens& tokens, const RowRect& row,
                 const PaletteItem& item) {
  const float right = row.max.x - tokens.Px(kInset);
  if (item.detail.empty()) {
    return right;
  }
  if (item.kind == PaletteKind::kCommand) {
    const ImVec2 size = KeyHintSize(tokens, item.detail);
    DrawKeyHint(list, ImVec2(right - size.x, CentredY(row, size.y)), tokens, item.detail);
    return right - size.x;
  }
  const FontScope font(tokens.fonts.regular, type_size::kCaption);
  const ImVec2 size = ImGui::CalcTextSize(item.detail.c_str());
  list.AddText(ImVec2(right - size.x, CentredY(row, size.y)), ToU32(tokens.colors->text_muted),
               item.detail.c_str());
  return right - size.x;
}

}  // namespace

float PaletteRowHeight(const Tokens& tokens) {
  return tokens.Hit(kRowHeight);
}

PaletteRowInput DrawPaletteRow(const Tokens& tokens, const PaletteItem& item,
                               const FuzzyMatch& match, bool selected) {
  const Palette& p = *tokens.colors;
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const RowRect row{
      .min = min,
      .max = ImVec2(min.x + ImGui::GetContentRegionAvail().x, min.y + PaletteRowHeight(tokens))};
  PaletteRowInput input;
  input.pressed =
      ImGui::InvisibleButton("##row", ImVec2(row.max.x - row.min.x, row.max.y - row.min.y));
  input.hovered = ImGui::IsItemHovered();
  if (!ImGui::IsItemVisible()) {
    return input;
  }
  ImDrawList& list = *ImGui::GetWindowDrawList();
  if (selected) {
    list.AddRectFilled(row.min, row.max, ToU32(p.bg_selected), tokens.Px(metrics::kRadiusControl));
  }
  const ImVec4& tone = selected ? p.text_primary : p.text_secondary;
  float x = row.min.x + tokens.Px(kInset);
  if (item.icon != 0) {
    const FontScope font(tokens.fonts.regular, type_size::kIcon);
    const std::string glyph = assets::IconUtf8(item.icon);
    list.AddText(ImVec2(x, CentredY(row, ImGui::CalcTextSize(glyph.c_str()).y)), ToU32(tone),
                 glyph.c_str());
  }
  x += tokens.Px(type_size::kIcon + kIconGap);
  const float detail = DrawDetail(list, tokens, row, item);
  DrawTitle(list, tokens, row, x, detail - tokens.Px(kDetailGap), item.title, match, tone);
  return input;
}

}  // namespace dsb::app_ui
