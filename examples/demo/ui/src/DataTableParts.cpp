#include "DataTableParts.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <imgui.h>

#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

bool IsDigit(char c) {
  return c >= '0' && c <= '9';
}

char Lower(char c) {
  return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

// The digits of the number at `pos`, without its thousands separators, and the position after.
std::string_view::size_type ReadNumber(std::string_view text, std::string_view::size_type pos,
                                       std::string& digits) {
  digits.clear();
  while (pos < text.size()) {
    if (IsDigit(text[pos])) {
      digits.push_back(text[pos]);
    } else if (text[pos] != ',' || pos + 1 >= text.size() || !IsDigit(text[pos + 1])) {
      break;
    }
    ++pos;
  }
  const auto first = digits.find_first_not_of('0');
  digits.erase(0, first == std::string::npos ? digits.size() : first);
  return pos;
}

// -1, 0 or 1 as the numbers starting at `i` in `a` and `j` in `b` compare; moves both past them.
int CompareNumbers(std::string_view a, std::string_view::size_type& i, std::string_view b,
                   std::string_view::size_type& j) {
  std::string left;
  std::string right;
  i = ReadNumber(a, i, left);
  j = ReadNumber(b, j, right);
  if (left.size() != right.size()) {
    return left.size() < right.size() ? -1 : 1;
  }
  const int order = left.compare(right);
  if (order == 0) {
    return 0;
  }
  return order < 0 ? -1 : 1;
}

}  // namespace

bool NaturalLess(std::string_view a, std::string_view b) noexcept {
  std::string_view::size_type i = 0;
  std::string_view::size_type j = 0;
  while (i < a.size() && j < b.size()) {
    if (IsDigit(a[i]) && IsDigit(b[j])) {
      const int order = CompareNumbers(a, i, b, j);
      if (order != 0) {
        return order < 0;
      }
      continue;
    }
    if (Lower(a[i]) != Lower(b[j])) {
      return Lower(a[i]) < Lower(b[j]);
    }
    ++i;
    ++j;
  }
  return a.size() - i < b.size() - j;
}

}  // namespace demo::ui

namespace demo::ui::detail {
namespace {

// The x where text of `width` starts in a cell from `left` that is `room` wide.
float AlignedX(Align align, float left, float room, float width) {
  switch (align) {
    case Align::Center:
      return std::round(left + ((room - width) * 0.5F));
    case Align::Right:
      return left + room - width;
    case Align::Left:
      break;
  }
  return left;
}

// A small filled triangle after a sorted column's title: up for ascending, down for descending.
void DrawSortArrow(ImDrawList& list, ImVec2 centre, float size, bool ascending, ImU32 color) {
  const float half = size * 0.5F;
  const float rise = std::round(size * 0.3F);
  const float tip = ascending ? centre.y - rise : centre.y + rise;
  const float base = ascending ? centre.y + rise : centre.y - rise;
  list.AddTriangleFilled(ImVec2(centre.x - half, base), ImVec2(centre.x + half, base),
                         ImVec2(centre.x, tip), color);
}

}  // namespace

float RowHeight(Density density) {
  const Metrics& m = CurrentTheme().metrics;
  switch (density) {
    case Density::Compact:
      return m.ForSize(Size::Small).height;
    case Density::Spacious:
      return m.ForSize(Size::Large).height;
    case Density::Normal:
      break;
  }
  return m.ForSize(Size::Medium).height;
}

std::vector<int> SortedRows(const DataTableProps& props) {
  std::vector<int> order(props.rows.size());
  for (std::size_t i = 0; i < order.size(); ++i) {
    order[i] = static_cast<int>(i);
  }
  if (props.sortColumn < 0 || std::cmp_greater_equal(props.sortColumn, props.columns.size())) {
    return order;
  }
  const auto column = static_cast<std::size_t>(props.sortColumn);
  const auto cell = [&](int row) -> std::string_view {
    const DataRow& data = props.rows[static_cast<std::size_t>(row)];
    return column < data.cells.size() ? data.cells[column] : std::string_view{};
  };
  std::ranges::stable_sort(order, [&](int a, int b) {
    return props.sortAscending ? NaturalLess(cell(a), cell(b)) : NaturalLess(cell(b), cell(a));
  });
  return order;
}

bool HeaderCell(const Column& column, SortState sort, float height) {
  const Theme& theme = CurrentTheme();
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const float room = std::max(1.0F, ImGui::GetContentRegionAvail().x);
  bool clicked = false;
  bool hovered = false;
  if (column.sortable) {
    clicked = ImGui::InvisibleButton("##sort", ImVec2(room, height), ImGuiButtonFlags_EnableNav);
    hovered = ImGui::IsItemHovered();
    if (hovered) {
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
  } else {
    ImGui::Dummy(ImVec2(room, height));
  }
  const detail::ScopedFont font(theme.fonts.semibold, theme.metrics.type.small);
  const float arrow = std::round(ImGui::GetFontSize() * 0.5F);
  const float arrow_room = sort == SortState::None ? 0.0F : arrow + theme.metrics.field.helperGap;
  const FittedText title = FitText(column.title, std::max(0.0F, room - arrow_room));
  // The arrow goes on the side away from the cell's edge text aligns to, so titles line up.
  const bool arrow_first = column.align == Align::Right;
  const float content = title.width + arrow_room;
  const float left = AlignedX(column.align, min.x, room, content);
  const float centre_y = min.y + (height * 0.5F);
  const ImU32 color =
      sort != SortState::None || hovered ? theme.colors.text : theme.colors.textSecondary;
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const float text_x = arrow_first ? left + arrow_room : left;
  DrawText(list, ImVec2(text_x, std::floor(centre_y - (ImGui::GetFontSize() * 0.5F))), color,
           title);
  if (sort != SortState::None) {
    const float arrow_x = arrow_first ? left + (arrow * 0.5F) : left + content - (arrow * 0.5F);
    DrawSortArrow(list, ImVec2(arrow_x, centre_y), arrow, sort == SortState::Ascending,
                  Faded(color));
  }
  return clicked;
}

void TextCell(std::string_view text, Align align, float height) {
  const Theme& theme = CurrentTheme();
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const float room = std::max(1.0F, ImGui::GetContentRegionAvail().x);
  const detail::ScopedFont font(theme.fonts.regular, theme.metrics.type.body);
  const FittedText fitted = FitText(text, room);
  const float top = std::floor(min.y + ((height - ImGui::GetFontSize()) * 0.5F));
  DrawText(*ImGui::GetWindowDrawList(), ImVec2(AlignedX(align, min.x, room, fitted.width), top),
           theme.colors.text, fitted);
  if (fitted.truncated && ImGui::IsWindowHovered()
      && ImGui::IsMouseHoveringRect(min, ImVec2(min.x + room, min.y + height))) {
    ImGui::SetTooltip("%.*s", static_cast<int>(text.size()), text.data());
  }
}

void SkeletonCell(int row, int column, Align align, float height) {
  const Theme& theme = CurrentTheme();
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const float room = std::max(1.0F, ImGui::GetContentRegionAvail().x);
  // Between 40 % and 85 % of the cell, in a pattern that does not repeat row by row.
  constexpr int kSteps = 4;
  const float share = 0.4F + (0.15F * static_cast<float>(((row * 3) + (column * 5)) % kSteps));
  const float width = std::round(room * share);
  const float bar = std::round(theme.metrics.type.body * theme.options.scale * 0.6F);
  const float left = AlignedX(align, min.x, room, width);
  const float top = std::round(min.y + ((height - bar) * 0.5F));
  ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(left, top), ImVec2(left + width, top + bar),
                                            Faded(theme.colors.track), bar * 0.5F);
}

}  // namespace demo::ui::detail
