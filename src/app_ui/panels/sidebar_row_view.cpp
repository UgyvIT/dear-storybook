#include "panels/sidebar_row_view.h"

#include <cmath>
#include <string>
#include <vector>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"
#include "dsb/base/strings.h"

#include "shortcuts.h"
#include "theme/color.h"
#include "widgets/badge.h"
#include "widgets/scopes.h"
#include "widgets/tooltip.h"

namespace dsb::app_ui {
namespace {

// Unscaled pixels. A chevron and its gap take one indent step, so a row's icon lines up with
// the chevron of the row below it and sibling names start at the same depth.
constexpr float kRowPadding = 4.0F;
constexpr float kChevronSize = 12.0F;
constexpr float kIconGap = 6.0F;
constexpr float kAccentBar = 2.0F;
constexpr float kStarSize = 22.0F;
constexpr float kGap = 8.0F;  // between a name and the badge or star after it

struct RowRect {
  ImVec2 min;
  ImVec2 max;
};

// A square column of `size` unscaled pixels starting at `x`, for one icon.
struct IconSlot {
  float x;
  float size;
};

// A horizontal stretch of the row that text is clipped to.
struct Span {
  float x;
  float end;
};

float CentredY(const RowRect& row, float height) {
  return std::round(row.min.y + ((row.max.y - row.min.y - height) * 0.5F));
}

void DrawBackground(ImDrawList& list, const Tokens& t, const RowRect& row, bool selected,
                    bool hovered) {
  const float radius = t.Px(metrics::kRadiusControl);
  if (selected) {
    // Square on the left, where the accent bar marks the row.
    list.AddRectFilled(row.min, row.max, ToU32(t.colors->bg_selected), radius,
                       ImDrawFlags_RoundRight);
    list.AddRectFilled(row.min, ImVec2(row.min.x + t.Px(kAccentBar), row.max.y),
                       ToU32(t.colors->accent));
  } else if (hovered) {
    list.AddRectFilled(row.min, row.max, ToU32(t.colors->bg_hover), radius);
  }
}

// The row's hit box: a Selectable, for navigation and activation, that draws no background of
// its own, because the row's background has to go under the nav cursor the Selectable draws.
bool HitBox(const Palette& p, bool selected, bool overlap, float height) {
  const ImVec4 clear = WithAlpha(p.bg_panel, 0.0F);
  const ColorScope invisible(
      {{ImGuiCol_Header, clear}, {ImGuiCol_HeaderHovered, clear}, {ImGuiCol_HeaderActive, clear}});
  return ImGui::Selectable("##row", selected,
                           overlap ? ImGuiSelectableFlags_AllowOverlap : ImGuiSelectableFlags_None,
                           ImVec2(0.0F, height));
}

void DrawIcon(ImDrawList& list, const Tokens& t, const RowRect& row, IconSlot slot, char32_t icon,
              const ImVec4& color) {
  const FontScope font(t.fonts.regular, slot.size);
  const std::string glyph = assets::IconUtf8(icon);
  const ImVec2 size = ImGui::CalcTextSize(glyph.c_str());
  list.AddText(
      ImVec2(std::round(slot.x + ((t.Px(slot.size) - size.x) * 0.5F)), CentredY(row, size.y)),
      ToU32(color), glyph.c_str());
}

// `text` in the current font, the bytes in `highlight` in the accent colour, clipped to `span`.
// Returns where the text ends.
float DrawLabel(ImDrawList& list, const Tokens& t, const RowRect& row, Span span,
                std::string_view text, const ImVec4& color,
                std::span<const std::size_t> highlight = {}) {
  std::vector<bool> lit(text.size(), false);
  for (const std::size_t position : highlight) {
    if (position < text.size()) {
      lit[position] = true;
    }
  }
  const float y = CentredY(row, ImGui::GetFontSize());
  float x = span.x;
  list.PushClipRect(ImVec2(span.x, row.min.y), ImVec2(span.end, row.max.y), true);
  std::size_t start = 0;
  while (start < text.size()) {
    std::size_t end = start + 1;
    while (end < text.size() && lit[end] == lit[start]) {
      ++end;
    }
    const char* first = text.data() + start;
    const char* last = text.data() + end;
    list.AddText(ImVec2(x, y), ToU32(lit[start] ? t.colors->accent : color), first, last);
    x += ImGui::CalcTextSize(first, last).x;
    start = end;
  }
  list.PopClipRect();
  return x;
}

void DrawHeader(ImDrawList& list, const Tokens& t, const SidebarRow& row, const RowRect& rect,
                float x) {
  const FontScope font(t.fonts.semibold, type_size::kCaption);
  DrawLabel(list, t, rect, {.x = x, .end = rect.max.x - t.Px(kRowPadding)}, ToUpperAscii(row.label),
            t.colors->text_muted);
}

void DrawComponent(ImDrawList& list, const Tokens& t, const SidebarRow& row, const RowRect& rect,
                   float x) {
  DrawIcon(list, t, rect, {.x = x, .size = type_size::kIcon}, icons::kBox,
           t.colors->text_secondary);
  const std::string count = std::to_string(row.count);
  const ImVec2 badge = BadgeSize(t, count);
  const float badge_x = rect.max.x - t.Px(kRowPadding) - badge.x;
  DrawBadge(list, ImVec2(badge_x, CentredY(rect, badge.y)), t, count);
  const FontScope font(t.fonts.regular, type_size::kTreeRow);
  DrawLabel(list, t, rect,
            {.x = x + t.Px(type_size::kIcon + kIconGap), .end = badge_x - t.Px(kGap)}, row.label,
            t.colors->text_primary, row.highlight);
}

void DrawStory(ImDrawList& list, const Tokens& t, const SidebarRow& row, const RowRect& rect,
               float x, bool selected) {
  const Palette& p = *t.colors;
  DrawIcon(list, t, rect, {.x = x, .size = type_size::kIcon}, icons::kBookmark,
           selected ? p.accent : p.text_muted);
  // The star's place stays free, so a name never runs under the star when it appears.
  Span span{.x = x + t.Px(type_size::kIcon + kIconGap),
            .end = rect.max.x - t.Px(kRowPadding + kStarSize + kGap)};
  const FontScope font(t.fonts.regular, type_size::kTreeRow);
  if (row.section != RowSection::kTree && row.story->component != nullptr) {
    // Outside the tree the component names the story: "Status badge / Warning".
    span.x = DrawLabel(list, t, rect, span, row.story->component->name + " / ", p.text_muted);
  }
  DrawLabel(list, t, rect, span, row.label, selected ? p.text_primary : p.text_secondary,
            row.highlight);
}

void DrawContent(const Tokens& t, const SidebarRow& row, const RowRect& rect, bool selected) {
  ImDrawList& list = *ImGui::GetWindowDrawList();
  float x =
      rect.min.x + t.Px(kRowPadding) + (static_cast<float>(row.level) * t.Px(metrics::kIndent));
  if (row.kind == RowKind::kStory) {
    DrawStory(list, t, row, rect, x, selected);
    return;
  }
  DrawIcon(list, t, rect, {.x = x, .size = kChevronSize},
           row.open ? icons::kChevronDown : icons::kChevronRight, t.colors->text_muted);
  x += t.Px(metrics::kIndent);
  if (row.kind == RowKind::kComponent) {
    DrawComponent(list, t, row, rect, x);
  } else {
    DrawHeader(list, t, row, rect, x);
  }
}

ImVec4 StarColor(const Palette& p, bool favourite, bool hovered) {
  if (favourite) {
    return p.accent;  // Lucide has no filled star; the accent marks it instead
  }
  return hovered ? p.text_primary : p.text_muted;
}

// The favourite toggle at the row's right end; returns whether it was clicked. It stays out
// of keyboard navigation, since it only exists while the mouse is over the row.
bool Star(const Tokens& t, const RowRect& row, bool favourite) {
  const float side = t.Px(kStarSize);
  const RowRect box{.min = ImVec2(row.max.x - t.Px(kRowPadding) - side, CentredY(row, side)),
                    .max = ImVec2(row.max.x - t.Px(kRowPadding), CentredY(row, side) + side)};
  ImGui::SetCursorScreenPos(box.min);
  const bool clicked = ImGui::InvisibleButton("favourite", ImVec2(side, side));
  DrawIcon(*ImGui::GetWindowDrawList(), t, box,
           {.x = box.min.x + ((side - t.Px(type_size::kIcon)) * 0.5F), .size = type_size::kIcon},
           icons::kStar, StarColor(*t.colors, favourite, ImGui::IsItemHovered()));
  ItemTooltip(t, favourite ? "Remove from favourites" : "Add to favourites");
  return clicked;
}

}  // namespace

RowInput DrawSidebarRow(const Tokens& tokens, const SidebarRow& row, const RowLook& look) {
  const float height = tokens.Px(metrics::kTreeRowHeight);
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const RowRect rect{.min = min,
                     .max = ImVec2(min.x + ImGui::GetContentRegionAvail().x, min.y + height)};
  const bool visible = ImGui::IsRectVisible(rect.min, rect.max);
  // Hover by rectangle: over the star the row's own item is not hovered, yet the row is.
  const bool hovered = visible
                       && ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)
                       && ImGui::IsMouseHoveringRect(rect.min, rect.max);
  if (visible) {
    DrawBackground(*ImGui::GetWindowDrawList(), tokens, rect, look.selected, hovered);
  }
  const bool story = row.kind == RowKind::kStory;
  RowInput input;
  input.pressed = HitBox(*tokens.colors, look.selected, story, height);
  if (ImGui::IsItemFocused()) {
    input.collapse = ImGui::IsKeyChordPressed(shortcut::kTreeCollapse);
    input.expand = ImGui::IsKeyChordPressed(shortcut::kTreeExpand);
  }
  if (!visible) {
    // Out of sight the item alone keeps the layout and lets navigation reach the row.
    if (look.reveal) {
      ImGui::SetScrollHereY(0.5F);
    }
    return input;
  }
  const ImVec2 next = ImGui::GetCursorScreenPos();
  DrawContent(tokens, row, rect, look.selected);
  if (story && (hovered || look.favourite)) {
    input.favourite = Star(tokens, rect, look.favourite);
    ImGui::SetCursorScreenPos(next);  // the star sits inside the row; go on below it
  }
  return input;
}

}  // namespace dsb::app_ui
