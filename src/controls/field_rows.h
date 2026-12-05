#pragma once

#include <imgui.h>

#include "dsb/describe/field.h"

#include "control_context.h"

namespace dsb::controls {

/// Draws the rows of one field: a single row for a value; a header row and nested rows for a
/// group, an optional holding a container, and a list. `slot` is set when the field is a list
/// element. Hidden fields draw nothing unless the options show them.
void DrawFieldRows(const describe::Field& field, const DrawContext& ctx,
                   const ElementSlot* slot = nullptr);

/// The value editor of a scalar field at the next item width; true when it wrote a value.
bool DrawEditor(const describe::Field& field, describe::ArgBuffers& buffers);

/// Where a row's value cell starts and ends, in screen coordinates.
struct ValueCell {
  ImVec2 start;
  float right = 0.0F;
};

/// Moves to the value cell of the current row and sets the next item's width to the cell,
/// less room for the remove button of a list element.
[[nodiscard]] ValueCell BeginValueCell(const ElementSlot* slot);
/// Ends the value cell: draws the remove button of a list element at its right end.
void EndValueCell(const ValueCell& cell, const ElementSlot* slot, const DrawContext& ctx);

}  // namespace dsb::controls
