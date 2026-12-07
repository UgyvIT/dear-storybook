#include "panels/props_table.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "imgui_flags.h"
#include "widgets/scopes.h"
#include "widgets/text.h"
#include "widgets/wide_table.h"

namespace dsb::app_ui {
namespace {

struct Column {
  const char* caption;
  float weight;  ///< Share of the width: descriptions get the most, names the least.
};

constexpr std::array kColumns{Column{"Name", 1.0F}, Column{"Type", 1.2F}, Column{"Default", 1.0F},
                              Column{"Constraints", 1.3F}, Column{"Description", 1.6F}};
constexpr ImVec2 kCellPadding{13.0F, 10.0F};
constexpr float kMaxCellWidth = 320.0F;  // unscaled: a cell's text wraps past this

// A cell's text as Row draws it: the face, its size and the text.
struct CellText {
  ImFont* font;
  float size;
  std::string_view text;
};

std::array<CellText, kColumns.size()> CellsOf(const Tokens& t, const PropRow& row) {
  return {CellText{t.fonts.mono, prose_size::kCode, row.name},
          CellText{t.fonts.mono, prose_size::kCode, row.type},
          CellText{t.fonts.mono, prose_size::kCode, row.default_value},
          CellText{t.fonts.regular, prose_size::kSmall, row.constraints},
          CellText{t.fonts.regular, prose_size::kSmall, row.doc}};
}

// What each column needs: its caption and its words whole, and its text on one line up to
// kMaxCellWidth. Each with a pixel to spare: a cell exactly as wide as its text would wrap it
// on rounding.
std::vector<TableColumn> MeasureColumns(const Tokens& t, std::span<const PropRow> rows) {
  std::vector<TableColumn> columns;
  columns.reserve(kColumns.size());
  for (const Column& column : kColumns) {
    const TextExtent caption = MeasureWords(t.fonts.semibold, prose_size::kSmall, column.caption);
    const float whole = std::ceil(caption.line) + 1.0F;
    columns.push_back({.weight = column.weight, .least = whole, .wish = whole});
  }
  const float limit = t.Px(kMaxCellWidth);
  for (const PropRow& row : rows) {
    const std::array cells = CellsOf(t, row);
    for (std::size_t i = 0; i < cells.size(); ++i) {
      const TextExtent extent = MeasureWords(cells.at(i).font, cells.at(i).size, cells.at(i).text);
      columns[i].least = std::max(columns[i].least, std::ceil(extent.word) + 1.0F);
      columns[i].wish = std::max(columns[i].wish, std::ceil(std::min(extent.line, limit)) + 1.0F);
    }
  }
  return columns;
}

// Text wrapped at the cell's edge.
void Cell(std::string_view text, ImFont* font, float size, const ImVec4& color) {
  ImGui::TableNextColumn();
  if (text.empty()) {
    return;
  }
  const FontScope face(font, size);
  const ColorScope tint(ImGuiCol_Text, color);
  ImGui::PushTextWrapPos(0.0F);
  ImGui::TextUnformatted(text.data(), text.data() + text.size());
  ImGui::PopTextWrapPos();
}

void Row(const Tokens& t, const PropRow& row) {
  const Palette& p = *t.colors;
  const std::array<const ImVec4*, kColumns.size()> colors = {
      &p.text_primary, &p.text_secondary, &p.text_secondary, &p.text_secondary, &p.text_secondary};
  ImGui::TableNextRow();
  const std::array cells = CellsOf(t, row);
  for (std::size_t i = 0; i < cells.size(); ++i) {
    Cell(cells.at(i).text, cells.at(i).font, cells.at(i).size, *colors.at(i));
  }
}

}  // namespace

void PropsTable(const Tokens& tokens, std::span<const PropRow> rows, float width) {
  if (rows.empty()) {
    Text(tokens, "This component has no props.", TextTone::kMuted);
    return;
  }
  const Palette& p = *tokens.colors;
  const ColorScope colors({{ImGuiCol_TableBorderLight, p.border_subtle},
                           {ImGuiCol_TableBorderStrong, p.border_subtle},
                           {ImGuiCol_TableHeaderBg, p.bg_sunken}});
  const StyleScope padding(ImGuiStyleVar_CellPadding,
                           ImVec2(tokens.Px(kCellPadding.x), tokens.Px(kCellPadding.y)));
  const int flags = CombineFlags(ImGuiTableFlags_BordersInnerH, ImGuiTableFlags_BordersOuterH,
                                 ImGuiTableFlags_PadOuterX, ImGuiTableFlags_NoSavedSettings);
  const WideTable table("##props", MeasureColumns(tokens, rows), flags, width);
  if (!table) {
    return;
  }
  // The header as a Markdown table's: SemiBold on the sunken band, in the prose size.
  ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
  for (const Column& column : kColumns) {
    Cell(column.caption, tokens.fonts.semibold, prose_size::kSmall, p.text_primary);
  }
  for (const PropRow& row : rows) {
    Row(tokens, row);
  }
}

}  // namespace dsb::app_ui
