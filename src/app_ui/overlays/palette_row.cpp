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

// Which characters of `title` the match lights.
std::vector<bool> Lit(std::string_view title, const FuzzyMatch& match) {
  std::vector<bool> lit(title.size(), false);
  for (const std::size_t position : match.positions) {
    if (position < title.size()) {
      lit[position] = true;
    }
  }
  return lit;
}

// Calls `run(text, lit)` for each run of `title` whose characters are all lit, or all not, in
// the run's face: matched characters in the bold one, the rest in the regular one, so the match
// reads without a colour. Returns how wide the runs are together.
template <typename Run>
float ForEachRun(const Tokens& tokens, std::string_view title, const std::vector<bool>& lit,
                 Run run) {
  float width = 0.0F;
  std::size_t start = 0;
  while (start < title.size()) {
    std::size_t stop = start + 1;
    while (stop < title.size() && lit[stop] == lit[start]) {
      ++stop;
    }
    const FontScope font(lit[start] ? tokens.fonts.semibold : tokens.fonts.regular,
                         type_size::kBody);
    const std::string_view text = title.substr(start, stop - start);
    run(text, lit[start], width);
    width += ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;
    start = stop;
  }
  return width;
}

// The title from `x`, clipped before `end`.
void DrawTitle(ImDrawList& list, const Tokens& tokens, const RowRect& row, float x, float end,
               std::string_view title, const std::vector<bool>& lit, const ImVec4& color) {
  const float y = CentredY(row, tokens.Px(type_size::kBody));
  list.PushClipRect(ImVec2(x, row.min.y), ImVec2(end, row.max.y), true);
  ForEachRun(tokens, title, lit, [&](std::string_view text, bool bold, float before) {
    list.AddText(ImVec2(x + before, y), ToU32(bold ? tokens.colors->text_primary : color),
                 text.data(), text.data() + text.size());
  });
  list.PopClipRect();
}

// How wide DrawDetail draws the item's detail; 0 without one.
float DetailWidth(const Tokens& tokens, const PaletteItem& item) {
  if (item.detail.empty()) {
    return 0.0F;
  }
  if (item.kind == PaletteKind::kCommand) {
    return KeyHintSize(tokens, item.detail).x;
  }
  const FontScope font(tokens.fonts.regular, type_size::kCaption);
  return ImGui::CalcTextSize(item.detail.c_str()).x;
}

// The shortcut as a key cap, or the category in muted text, ending at `right`.
void DrawDetail(ImDrawList& list, const Tokens& tokens, const RowRect& row, const PaletteItem& item,
                float right) {
  if (item.kind == PaletteKind::kCommand) {
    const ImVec2 size = KeyHintSize(tokens, item.detail);
    DrawKeyHint(list, ImVec2(right - size.x, CentredY(row, size.y)), tokens, item.detail);
    return;
  }
  const FontScope font(tokens.fonts.regular, type_size::kCaption);
  const ImVec2 size = ImGui::CalcTextSize(item.detail.c_str());
  list.AddText(ImVec2(right - size.x, CentredY(row, size.y)), ToU32(tokens.colors->text_muted),
               item.detail.c_str());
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
  // Measured in the order they are drawn, which keeps the font atlas as it was.
  const float right = row.max.x - tokens.Px(kInset);
  const float detail = DetailWidth(tokens, item);
  const std::vector<bool> lit = Lit(item.title, match);
  const float title = ForEachRun(tokens, item.title, lit, [](std::string_view, bool, float) {});
  // The detail only beside the whole title: on a phone at twice the size the shortcuts left the
  // titles a few letters ("Zoo", "Act"). A title too long for the row is cut at its end.
  float end = right;
  if (detail > 0.0F && x + title + tokens.Px(kDetailGap) + detail <= right) {
    DrawDetail(list, tokens, row, item, right);
    end = right - detail - tokens.Px(kDetailGap);
  }
  DrawTitle(list, tokens, row, x, end, item.title, lit, tone);
  return input;
}

}  // namespace dsb::app_ui
