// Stories of demo::ui::DataTable: ten generated customer rows, the empty, loading and error
// states, a striped compact table, selectable rows, and the table on a phone.

#include "demo/ui/DataTable.h"

#include <array>
#include <cstddef>
#include <format>
#include <string_view>

#include "dsb/dsb.h"

#include "DataTableRows.h"

namespace demo::storybook {
namespace {

using ui::Align;
using ui::Column;
using ui::DataTable;
using ui::DataTableProps;

constexpr std::string_view kDoc =
    R"md(A data table lists records with the same fields, one per row, under a header that names the
fields. It fills the available width: give fixed widths to short columns and let one column
(usually the name) take the rest. Align numbers to the right so their digits line up.

Sortable columns sort by their header, in natural order, so "$1,240" comes after "$980". The
sort is controlled: write `sortColumn` and `sortAscending` back from the result. With
`selectable`, each row gets a checkbox and the header one that selects all.

While the rows load, skeleton bars hold their place; an `error` replaces them with a message,
and an empty table says so with `emptyText`. The stories generate their rows from the story's
random generator, so every snapshot shows the same customers.

```cpp
const auto table = demo::ui::DataTable("##customers", {.rows = rows, .sortColumn = sort});
sort = table.sortColumn;
```
)md";

constexpr std::string_view kForcedError = "The server did not answer. Try again in a moment.";

// The phone has room for the name, the status and the revenue only.
constexpr std::array<Column, 3> kPhoneColumns{{
    {.title = "Customer", .sortable = true},
    {.title = "Status", .width = 84.0F},
    {.title = "MRR", .width = 76.0F, .align = Align::Right, .sortable = true},
}};

// The table with the forced loading and error states applied, its sort written back, and its
// events reported.
void Show(DataTableProps& props, dsb::Ctx& ctx) {
  DataTableProps shown = props;
  shown.loading = shown.loading || ctx.Forced().loading;
  if (ctx.Forced().error && shown.error.empty()) {
    shown.error = kForcedError;
  }
  const ui::DataTableResult result = DataTable("##table", shown);
  if (result.sortChanged) {
    props.sortColumn = result.sortColumn;
    props.sortAscending = result.sortAscending;
    const auto column = static_cast<std::size_t>(result.sortColumn);
    ctx.Action("sorted", std::format("{} {}", props.columns[column].title,
                                     result.sortAscending ? "ascending" : "descending"));
  }
  if (result.selectionChanged) {
    ctx.Action("selected", std::format("{} rows", result.selectedCount));
  }
  if (result.clickedRow >= 0) {
    const ui::DataRow& row = props.rows[static_cast<std::size_t>(result.clickedRow)];
    ctx.Action("row clicked", row.cells.empty() ? std::string_view{} : row.cells.front());
  }
}

// Every story but Empty shows the generated customers until its rows are edited.
void DrawCustomers(DataTableProps& props, dsb::Ctx& ctx) {
  if (props.rows.empty()) {
    props.rows = CustomerRows(ctx.Rng());
  }
  Show(props, ctx);
}

// Cells go by position, so the phone's table gets rows without the plan it leaves out.
void DrawOnPhone(DataTableProps& props, dsb::Ctx& ctx) {
  if (props.rows.empty()) {
    props.rows = CustomerRowsWithoutPlan(ctx.Rng());
  }
  Show(props, ctx);
}

const dsb::Component<DataTableProps> kDataTable{
    .title = "Data/Data table",
    .doc = kDoc,
    .render = DrawCustomers,
    .stories =
        {
            {.name = "Ten rows"},
            {.name = "Empty", .doc = "No rows: the empty text takes their place.", .render = Show},
            {.name = "Loading (skeleton)", .args = [](DataTableProps& p) { p.loading = true; }},
            {.name = "Error", .args = [](DataTableProps& p) { p.error = kForcedError; }},
            {.name = "Striped compact",
             .args =
                 [](DataTableProps& p) {
                   p.striped = true;
                   p.density = ui::Density::Compact;
                 }},
            {.name = "Selectable",
             .args =
                 [](DataTableProps& p) {
                   p.selectable = true;
                   p.sortColumn = 3;
                   p.sortAscending = false;
                 }},
            {.name = "Phone viewport",
             .doc = "Three columns on a 390 px wide phone, in both schemes.",
             .args = [](DataTableProps& p) { p.columns = kPhoneColumns; },
             .render = DrawOnPhone,
             .modes = {"dark,phone", "light,phone"}},
        },
    .decorators = {.container_width = 560.0F}};

}  // namespace
}  // namespace demo::storybook
