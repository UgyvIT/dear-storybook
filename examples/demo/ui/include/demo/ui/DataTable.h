#pragma once

#include <array>
#include <span>
#include <string_view>

#include "demo/ui/Density.h"

namespace demo::ui {

/// Where the text of a column sits in its cells.
enum class Align { Left, Center, Right };

/// One column of a DataTable.
struct Column {
  std::string_view title;
  float width = 0.0F;  ///< In logical pixels; 0 shares out the width the fixed columns leave.
  Align align = Align::Left;
  bool sortable = false;  ///< The header sorts the rows by this column when clicked.
};

template <class V>
void Describe(Column& c, V& v) {
  v.field("title", c.title);
  v.field("width", c.width).range(0, 600).unit("px").doc("0 shares out the remaining width.");
  v.field("align", c.align).doc("Right for numbers, so their digits line up.");
  v.field("sortable", c.sortable);
}

/// One row of a DataTable: a cell for each column, as text.
struct DataRow {
  std::span<const std::string_view> cells{};
};

template <class V>
void Describe(DataRow& r, V& v) {
  v.field("cells", r.cells).doc("One per column, in column order.");
}

/// The columns of a DataTable that names none: a customer list.
inline constexpr std::array<Column, 4> kDataTableDefaultColumns{{
    {.title = "Customer", .sortable = true},
    {.title = "Plan", .width = 110.0F, .sortable = true},
    {.title = "Status", .width = 100.0F},
    {.title = "MRR", .width = 90.0F, .align = Align::Right, .sortable = true},
}};

struct DataTableProps {
  std::span<const Column> columns = kDataTableDefaultColumns;
  std::span<const DataRow> rows{};
  Density density = Density::Normal;  ///< The row height, apart from the theme's density.
  bool striped = false;               ///< Tints every other row, for wide tables.
  bool selectable = false;            ///< Adds a checkbox to each row and one to select all.
  bool loading = false;               ///< Shows skeleton rows instead of the rows.
  std::string_view error{};           ///< Replaces the rows with this message.
  std::string_view emptyText = "No customers yet";
  int sortColumn = -1;  ///< The column the rows are sorted by; -1 keeps their order.
  bool sortAscending = true;
};

struct DataTableResult {
  bool sortChanged = false;  ///< A header was clicked: write the sort back into the props.
  int sortColumn = -1;
  bool sortAscending = true;
  bool selectionChanged = false;
  int selectedCount = 0;  ///< Rows selected after this frame.
  int clickedRow = -1;    ///< The index into `rows` of a row clicked this frame, or -1.
  int hoveredRow = -1;    ///< The index into `rows` of the row under the mouse, or -1.
};

/// A table of text rows under a header, filling the available width. Sortable columns sort
/// by their header in natural order (numbers by value, "$1,240" after "$980"); the sort is
/// controlled, like the Tabs selection. With `selectable`, Dear ImGui's storage keeps which
/// rows are selected, by their index in `rows`. Loading, error and empty states replace the
/// rows. `id` is the Dear ImGui id, unique in the window ("##customers").
DataTableResult DataTable(const char* id, const DataTableProps& props = {});

/// The order sortable columns use: case-insensitive, with runs of digits (and the thousands
/// separators between them) compared by value, and characters beyond ASCII by their UTF-8 bytes,
/// after the ASCII ones.
[[nodiscard]] bool NaturalLess(std::string_view a, std::string_view b) noexcept;

template <class V>
void Describe(DataTableProps& p, V& v) {
  v.field("columns", p.columns);
  v.field("rows", p.rows).doc("The stories generate them from the story's random generator.");
  v.field("density", p.density).doc("Compact for dense tools, Spacious for touch.");
  v.field("striped", p.striped).doc("Tints every other row.");
  v.field("selectable", p.selectable).doc("Adds checkboxes to select rows.");
  v.field("loading", p.loading).doc("Skeleton rows while the data loads.");
  v.field("error", p.error).doc("Why the rows could not be loaded; replaces them.");
  v.field("emptyText", p.emptyText).doc("Shown when there are no rows.");
  v.field("sortColumn", p.sortColumn).range(-1, 20).doc("-1 keeps the rows' order.");
  v.field("sortAscending", p.sortAscending);
}

}  // namespace demo::ui
