#include "panels/props_table.h"

#include <array>
#include <string_view>

#include <imgui.h>

#include "imgui_flags.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

struct Column {
  const char* caption;
  float weight;  ///< Share of the width: descriptions get the most, names the least.
};

constexpr std::array kColumns{Column{"Name", 1.0F}, Column{"Type", 1.2F}, Column{"Default", 1.0F},
                              Column{"Constraints", 1.3F}, Column{"Description", 1.6F}};
constexpr ImVec2 kCellPadding{13.0F, 10.0F};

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
  ImGui::TableNextRow();
  Cell(row.name, t.fonts.mono, prose_size::kCode, p.text_primary);
  Cell(row.type, t.fonts.mono, prose_size::kCode, p.info);
  Cell(row.default_value, t.fonts.mono, prose_size::kCode, p.text_secondary);
  Cell(row.constraints, t.fonts.regular, prose_size::kSmall, p.text_secondary);
  Cell(row.doc, t.fonts.regular, prose_size::kSmall, p.text_secondary);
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
                                 ImGuiTableFlags_PadOuterX, ImGuiTableFlags_SizingStretchProp,
                                 ImGuiTableFlags_NoSavedSettings);
  if (!ImGui::BeginTable("##props", static_cast<int>(kColumns.size()), flags,
                         ImVec2(width, 0.0F))) {
    return;
  }
  for (const Column& column : kColumns) {
    ImGui::TableSetupColumn(column.caption, ImGuiTableColumnFlags_WidthStretch, column.weight);
  }
  // The header as a Markdown table's: SemiBold on the sunken band, in the prose size.
  ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
  for (const Column& column : kColumns) {
    Cell(column.caption, tokens.fonts.semibold, prose_size::kSmall, p.text_primary);
  }
  for (const PropRow& row : rows) {
    Row(tokens, row);
  }
  ImGui::EndTable();
}

}  // namespace dsb::app_ui
