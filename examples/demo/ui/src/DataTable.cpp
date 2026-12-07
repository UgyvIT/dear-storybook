#include "demo/ui/DataTable.h"

#include <cmath>
#include <cstddef>
#include <string_view>
#include <utility>

#include <imgui.h>

#include "DataTableParts.h"
#include "demo/ui/Alert.h"
#include "demo/ui/Checkbox.h"
#include "demo/ui/EmptyState.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

// The skeleton shows this many rows while the real ones load.
constexpr int kSkeletonRows = 5;
// The opacity of the text colour on every other row of a striped table.
constexpr float kStripeOpacity = 0.035F;

// What a table shows instead of a message, and where its selection is kept.
struct TableContext {
  const DataTableProps* props = nullptr;
  float rowHeight = 0.0F;
  ImGuiStorage* storage = nullptr;
  ImGuiID selection = 0;   ///< The base of the selection's storage keys, one per row index.
  bool showsRows = false;  ///< False while skeleton rows, an error or the empty text stand in.
};

ImGuiID SelectionKey(const TableContext& table, int row) {
  return table.selection + static_cast<ImGuiID>(row) + 1U;
}

int CountSelected(const TableContext& table) {
  int count = 0;
  for (std::size_t row = 0; row < table.props->rows.size(); ++row) {
    count += table.storage->GetBool(SelectionKey(table, static_cast<int>(row))) ? 1 : 0;
  }
  return count;
}

ImGuiTableFlags FlagsFor(const DataTableProps& props) {
  unsigned flags = static_cast<unsigned>(ImGuiTableFlags_BordersInnerH)
                   | static_cast<unsigned>(ImGuiTableFlags_PadOuterX)
                   | static_cast<unsigned>(ImGuiTableFlags_NoSavedSettings)
                   | static_cast<unsigned>(ImGuiTableFlags_SizingFixedFit);
  if (props.striped) {
    flags |= static_cast<unsigned>(ImGuiTableFlags_RowBg);
  }
  return static_cast<ImGuiTableFlags>(flags);
}

void SetupColumns(const DataTableProps& props) {
  const Theme& theme = CurrentTheme();
  if (props.selectable) {
    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, theme.metrics.toggle.box);
  }
  for (const Column& column : props.columns) {
    if (column.width > 0.0F) {
      ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed,
                              std::round(column.width * theme.options.scale));
    } else {
      ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 1.0F);
    }
  }
}

// A checkbox without a label, centred in a row of the table.
bool RowCheckbox(const char* id, float row_height, CheckboxProps box) {
  const float item = CurrentTheme().metrics.ForSize(Size::Small).height;
  const ImVec2 cell = ImGui::GetCursorScreenPos();
  ImGui::SetCursorScreenPos(ImVec2(cell.x, cell.y + std::floor((row_height - item) * 0.5F)));
  box.label = {};
  return Checkbox(id, box).changed;
}

void HeaderRow(const TableContext& table, DataTableResult& result) {
  const DataTableProps& props = *table.props;
  ImGui::TableNextRow(ImGuiTableRowFlags_Headers, table.rowHeight);
  if (props.selectable) {
    ImGui::TableNextColumn();
    const int count = result.selectedCount;
    const bool all = count > 0 && std::cmp_equal(count, props.rows.size());
    // Rows not shown are not for the box to select.
    if (RowCheckbox(
            "##all", table.rowHeight,
            {.checked = all, .indeterminate = count > 0 && !all, .disabled = !table.showsRows})) {
      for (std::size_t row = 0; row < props.rows.size(); ++row) {
        table.storage->SetBool(SelectionKey(table, static_cast<int>(row)), !all);
      }
      result.selectionChanged = true;
      result.selectedCount = all ? 0 : static_cast<int>(props.rows.size());
    }
  }
  for (std::size_t i = 0; i < props.columns.size(); ++i) {
    ImGui::TableNextColumn();
    const int index = static_cast<int>(i);
    detail::SortState sort = detail::SortState::None;
    if (index == props.sortColumn) {
      sort = props.sortAscending ? detail::SortState::Ascending : detail::SortState::Descending;
    }
    ImGui::PushID(index);
    if (detail::HeaderCell(props.columns[i], sort, table.rowHeight)) {
      result.sortChanged = true;
      result.sortColumn = index;
      // A new column sorts ascending first; the sorted one flips.
      result.sortAscending = index == props.sortColumn ? !props.sortAscending : true;
    }
    ImGui::PopID();
  }
}

// One row: a selectable that spans the columns, for the hover tint and the click, under the
// checkbox and the cells.
void BodyRow(const TableContext& table, int row, DataTableResult& result) {
  const DataTableProps& props = *table.props;
  const DataRow& data = props.rows[static_cast<std::size_t>(row)];
  const ImGuiID key = SelectionKey(table, row);
  const bool selected = props.selectable && table.storage->GetBool(key);
  ImGui::TableNextRow(0, table.rowHeight);
  ImGui::TableNextColumn();
  ImGui::PushID(row);
  const ImVec2 cell = ImGui::GetCursorScreenPos();
  const auto flags =
      static_cast<ImGuiSelectableFlags>(static_cast<unsigned>(ImGuiSelectableFlags_SpanAllColumns)
                                        | static_cast<unsigned>(ImGuiSelectableFlags_AllowOverlap));
  const bool clicked = ImGui::Selectable("##row", selected, flags, ImVec2(0.0F, table.rowHeight));
  if (ImGui::IsItemHovered()) {
    result.hoveredRow = row;
  }
  ImGui::SetCursorScreenPos(cell);
  bool toggled = clicked && props.selectable;
  if (props.selectable) {
    toggled = RowCheckbox("##select", table.rowHeight, {.checked = selected}) || toggled;
    ImGui::TableNextColumn();
  }
  if (clicked) {
    result.clickedRow = row;
  }
  if (toggled) {
    table.storage->SetBool(key, !selected);
    result.selectionChanged = true;
    result.selectedCount += selected ? -1 : 1;
  }
  for (std::size_t i = 0; i < props.columns.size(); ++i) {
    if (i > 0) {
      ImGui::TableNextColumn();
    }
    detail::TextCell(i < data.cells.size() ? data.cells[i] : std::string_view{},
                     props.columns[i].align, table.rowHeight);
  }
  ImGui::PopID();
}

void SkeletonRows(const TableContext& table) {
  const DataTableProps& props = *table.props;
  for (int row = 0; row < kSkeletonRows; ++row) {
    ImGui::TableNextRow(0, table.rowHeight);
    if (props.selectable) {
      ImGui::TableNextColumn();
    }
    for (std::size_t i = 0; i < props.columns.size(); ++i) {
      ImGui::TableNextColumn();
      detail::SkeletonCell(row, static_cast<int>(i), props.columns[i].align, table.rowHeight);
    }
  }
}

// What replaces the rows when there are none to show: the error, or the empty text.
void BodyMessage(const DataTableProps& props) {
  ImGui::Dummy(ImVec2(0.0F, CurrentTheme().metrics.spacing));
  if (!props.error.empty()) {
    Alert("##error",
          {.title = "Could not load the rows", .message = props.error, .tone = Tone::Danger});
    return;
  }
  EmptyState("##empty", {.title = props.emptyText, .message = {}, .compact = true});
}

}  // namespace

DataTableResult DataTable(const char* id, const DataTableProps& props) {
  const Theme& theme = CurrentTheme();
  ImGui::PushID(id);
  const TableContext table{
      .props = &props,
      .rowHeight = detail::RowHeight(props.density),
      .storage = ImGui::GetStateStorage(),
      .selection = ImGui::GetID("##selection"),
      .showsRows = !props.loading && props.error.empty() && !props.rows.empty()};
  DataTableResult result{.sortColumn = props.sortColumn, .sortAscending = props.sortAscending};
  result.selectedCount = props.selectable ? CountSelected(table) : 0;
  const auto columns = static_cast<int>(props.columns.size()) + (props.selectable ? 1 : 0);
  ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(theme.metrics.spacing, 0.0F));
  // Rows tint like ghost buttons: quietly on hover, a step more when selected. Stripes are
  // fainter still, so a hovered striped row stands out too.
  ImGui::PushStyleColor(ImGuiCol_Header, theme.colors.subtleActive);
  ImGui::PushStyleColor(ImGuiCol_HeaderHovered, theme.colors.subtleHovered);
  ImGui::PushStyleColor(ImGuiCol_HeaderActive, theme.colors.subtleActive);
  ImVec4 stripe = ImGui::ColorConvertU32ToFloat4(theme.colors.text);
  stripe.w = kStripeOpacity;
  ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, stripe);
  if (columns > 0 && ImGui::BeginTable("##table", columns, FlagsFor(props))) {
    SetupColumns(props);
    HeaderRow(table, result);
    if (props.loading) {
      SkeletonRows(table);
    } else if (table.showsRows) {
      for (const int row : detail::SortedRows(props)) {
        BodyRow(table, row, result);
      }
    }
    ImGui::EndTable();
  }
  ImGui::PopStyleColor(4);
  ImGui::PopStyleVar();
  if (!props.loading && !table.showsRows) {
    BodyMessage(props);
  }
  ImGui::PopID();
  return result;
}

}  // namespace demo::ui
