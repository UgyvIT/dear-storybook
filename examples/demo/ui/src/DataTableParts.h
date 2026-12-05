#pragma once

// The cells of demo::ui::DataTable: the header with its sort arrows, text cells, skeleton
// bars, and the sorting of the rows.

#include <string_view>
#include <vector>

#include "demo/ui/DataTable.h"

namespace demo::ui::detail {

/// How a column is sorted, as its header shows it.
enum class SortState { None, Ascending, Descending };

/// The height of a row at `density`: the height of a control of the matching size.
[[nodiscard]] float RowHeight(Density density);

/// The indices into `props.rows` in the order to show them: sorted by `props.sortColumn`, or as
/// given when it names no column. Rows without that cell sort first.
[[nodiscard]] std::vector<int> SortedRows(const DataTableProps& props);

/// The header cell of the current table column; reports a click on a sortable column.
bool HeaderCell(const Column& column, SortState sort, float height);

/// A body cell of the current table column: `text` aligned and shortened to the cell, with the
/// whole text in a tooltip when it is shortened.
void TextCell(std::string_view text, Align align, float height);

/// A placeholder bar in the current table column while the rows load. Its length varies with
/// `row` and `column`, so the skeleton looks like text rather than a grid.
void SkeletonCell(int row, int column, Align align, float height);

}  // namespace demo::ui::detail
