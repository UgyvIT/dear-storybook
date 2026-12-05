#pragma once

#include <span>

#include "panels/props_rows.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// Draws `rows` as the Docs panel's props table from the cursor, `width` pixels wide: name,
/// type and default in monospace (the type in the syntax colour of types), then constraints
/// and description, each wrapped in its column, under a SemiBold caption row. No rows: "This
/// component has no props."
void PropsTable(const Tokens& tokens, std::span<const PropRow> rows, float width);

}  // namespace dsb::app_ui
