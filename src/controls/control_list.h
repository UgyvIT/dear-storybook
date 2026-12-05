#pragma once

#include "dsb/describe/field.h"

#include "control_context.h"

namespace dsb::controls {

/// A list: a collapsible header row with the element count and an add button, then one row
/// (or one section) per element, each with a drag handle and a remove button.
void DrawListRows(const describe::Field& field, const DrawContext& ctx, const ElementSlot* slot);

}  // namespace dsb::controls
