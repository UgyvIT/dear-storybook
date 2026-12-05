#pragma once

// Rows for the DataTable stories: customers generated from the story's random generator.

#include <span>

#include "dsb/base/random.h"

#include "demo/ui/DataTable.h"

namespace demo::storybook {

/// Ten customer rows (name, plan, status, monthly revenue), generated from `rng` on the first
/// call and kept for the program's lifetime: the props view them. The harness seeds the
/// generator the same way for every story, so the rows are the same in every snapshot.
[[nodiscard]] std::span<const ui::DataRow> CustomerRows(dsb::Random& rng);

/// The same customers without their plan, for a table that leaves that column out.
[[nodiscard]] std::span<const ui::DataRow> CustomerRowsWithoutPlan(dsb::Random& rng);

}  // namespace demo::storybook
