#include "markdown/md_blocks.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

#include <imgui.h>

#include "imgui_flags.h"
#include "markdown/inline_text.h"
#include "panels/code_block.h"
#include "theme/color.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr float kListIndent = 24.0F;   // per list level; the item's marker sits in it
constexpr float kQuoteIndent = 16.0F;  // per quote level; the quote's bar sits in it
constexpr float kQuoteBar = 3.0F;
constexpr float kBulletInset = 12.0F;  // from the item's text to the bullet's centre
constexpr float kBulletRadius = 2.5F;
constexpr float kNumberGap = 6.0F;  // from an item's number to its text
constexpr ImVec2 kCellPadding{10.0F, 6.0F};

InlineLook BodyLook(const Tokens& t) {
  return {.font = t.fonts.regular,
          .size = prose_size::kBody,
          .color = t.colors->text_secondary,
          .line_height = prose_size::kBodyLineHeight};
}

InlineLook HeadingLook(const Tokens& t, int level) {
  InlineLook look{.font = t.fonts.semibold, .color = t.colors->text_primary};
  if (level <= 1) {
    look.size = prose_size::kHeading1;
    look.line_height = 36.0F;
  } else if (level == 2) {
    look.size = prose_size::kHeading2;
    look.line_height = 30.0F;
  } else if (level == 3) {
    look.size = prose_size::kHeading3;
    look.line_height = 26.0F;
  } else {  // levels 4 to 6: body size, set apart by weight alone
    look.size = prose_size::kBody;
    look.line_height = prose_size::kBodyLineHeight;
  }
  return look;
}

// A bullet by depth (disc, circle, square), or the item's number, right-aligned in the indent.
void ListMarker(const Tokens& t, const MdBlock& item) {
  const ImVec2 text = ImGui::GetCursorScreenPos();
  if (item.number) {
    const MdSpan number{.text = std::to_string(*item.number) + "."};
    float width = 0.0F;
    {
      const FontScope font(t.fonts.regular, prose_size::kBody);
      width = ImGui::CalcTextSize(number.text.c_str()).x;
    }
    // Drawn as inline text, so the number shares the item's baseline exactly.
    ImGui::SetCursorScreenPos(ImVec2(text.x - t.Px(kNumberGap) - width, text.y));
    InlineLook look = BodyLook(t);
    look.color = t.colors->text_muted;
    InlineText(t, std::span(&number, 1), look, width + 1.0F);
    ImGui::SetCursorScreenPos(text);
    return;
  }
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const ImU32 color = ToU32(t.colors->text_muted);
  const ImVec2 centre(std::round(text.x - t.Px(kBulletInset)) + 0.5F,
                      std::round(text.y + (t.Px(prose_size::kBodyLineHeight) * 0.5F)) + 0.5F);
  const float radius = t.Px(kBulletRadius);
  if (item.list_depth <= 1) {
    list.AddCircleFilled(centre, radius, color);
  } else if (item.list_depth == 2) {
    list.AddCircle(centre, radius, color, 0, t.Px(1.0F));
  } else {
    list.AddRectFilled(ImVec2(centre.x - radius, centre.y - radius),
                       ImVec2(centre.x + radius, centre.y + radius), color);
  }
}

void Rule(const Tokens& t, float width) {
  const ImVec2 pos = ImGui::GetCursorScreenPos();
  ImGui::GetWindowDrawList()->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + t.Px(1.0F)),
                                            ToU32(t.colors->border_subtle));
  ImGui::Dummy(ImVec2(width, t.Px(1.0F)));
}

// A GitHub table: equal columns, the header row in SemiBold on a sunken band, rows divided by
// subtle rules.
void Table(const Tokens& t, const MdBlock& block, float width) {
  std::size_t columns = 0;
  for (const std::vector<MdCell>& row : block.rows) {
    columns = std::max(columns, row.size());
  }
  if (columns == 0) {
    ImGui::Dummy(ImVec2(width, 0.0F));
    return;
  }
  const Palette& p = *t.colors;
  const ColorScope colors({{ImGuiCol_TableBorderLight, p.border_subtle},
                           {ImGuiCol_TableBorderStrong, p.border_subtle},
                           {ImGuiCol_TableHeaderBg, p.bg_sunken}});
  const StyleScope padding(ImGuiStyleVar_CellPadding,
                           ImVec2(t.Px(kCellPadding.x), t.Px(kCellPadding.y)));
  const int flags = CombineFlags(ImGuiTableFlags_BordersInnerH, ImGuiTableFlags_BordersOuterH,
                                 ImGuiTableFlags_PadOuterX, ImGuiTableFlags_SizingStretchSame,
                                 ImGuiTableFlags_NoSavedSettings);
  if (!ImGui::BeginTable("##table", static_cast<int>(columns), flags, ImVec2(width, 0.0F))) {
    return;
  }
  InlineLook header = BodyLook(t);
  header.font = t.fonts.semibold;
  header.color = p.text_primary;
  for (std::size_t row = 0; row < block.rows.size(); ++row) {
    const bool is_header = std::cmp_less(row, block.header_rows);
    ImGui::TableNextRow(is_header ? ImGuiTableRowFlags_Headers : ImGuiTableRowFlags_None);
    for (const MdCell& cell : block.rows[row]) {
      ImGui::TableNextColumn();
      InlineText(t, cell, is_header ? header : BodyLook(t), ImGui::GetContentRegionAvail().x);
    }
  }
  ImGui::EndTable();
}

}  // namespace

BlockMargins MarginsOf(const MdBlock& block) noexcept {
  switch (block.kind) {
    case MdBlockKind::kHeading:
      return block.level <= 2 ? BlockMargins{.top = 24.0F, .bottom = 10.0F}
                              : BlockMargins{.top = 18.0F, .bottom = 8.0F};
    case MdBlockKind::kListItem:
      return {.top = 4.0F, .bottom = 4.0F};
    case MdBlockKind::kRule:
      return {.top = 20.0F, .bottom = 20.0F};
    case MdBlockKind::kParagraph:
    case MdBlockKind::kCode:
    case MdBlockKind::kTable:
      break;
  }
  // Inside a list item, a block continues the item and stays closer to it.
  return block.list_depth > 0 ? BlockMargins{.top = 8.0F, .bottom = 8.0F}
                              : BlockMargins{.top = 12.0F, .bottom = 12.0F};
}

float IndentOf(const MdBlock& block) noexcept {
  return (static_cast<float>(block.quote_depth) * kQuoteIndent)
         + (static_cast<float>(block.list_depth) * kListIndent);
}

void DrawBlock(const Tokens& tokens, const MdBlock& block, std::span<const Token> highlight,
               float width) {
  switch (block.kind) {
    case MdBlockKind::kHeading:
      InlineText(tokens, block.spans, HeadingLook(tokens, block.level), width);
      break;
    case MdBlockKind::kParagraph:
      InlineText(tokens, block.spans, BodyLook(tokens), width);
      break;
    case MdBlockKind::kListItem:
      ListMarker(tokens, block);
      InlineText(tokens, block.spans, BodyLook(tokens), width);
      break;
    case MdBlockKind::kCode:
      CodeBlock(tokens, "##code", block.code, highlight,
                {.width = width, .font_size = prose_size::kCode});
      break;
    case MdBlockKind::kRule:
      Rule(tokens, width);
      break;
    case MdBlockKind::kTable:
      Table(tokens, block, width);
      break;
  }
}

void DrawQuoteBars(const Tokens& tokens, const MdBlock& block, const MdBlock* previous, float left,
                   float joined_top, float top, float bottom) {
  ImDrawList& list = *ImGui::GetWindowDrawList();
  for (int depth = 0; depth < block.quote_depth; ++depth) {
    const bool joined = previous != nullptr && previous->quote_depth > depth;
    const float x = std::round(left + tokens.Px(static_cast<float>(depth) * kQuoteIndent));
    list.AddRectFilled(ImVec2(x, joined ? joined_top : top),
                       ImVec2(x + tokens.Px(kQuoteBar), bottom),
                       ToU32(tokens.colors->border_strong));
  }
}

}  // namespace dsb::app_ui
