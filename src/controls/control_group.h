#pragma once

#include "dsb/describe/field.h"

#include "control_context.h"

namespace dsb::controls {

/// A group: a collapsible header row (open by default), then its members' rows, indented.
void DrawGroupRows(const describe::Field& field, const DrawContext& ctx, const ElementSlot* slot);

}  // namespace dsb::controls
