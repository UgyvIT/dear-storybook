#pragma once

#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/field.h"
#include "dsb/describe/field_value.h"

#include "control_context.h"

namespace dsb::controls {

/// The ImGui label of every value editor; rows push the field's path as ID scope.
inline constexpr const char* kValueId = "##value";

/// Whether `field` differs from `default_field` (the same path in the defaults tree), as
/// describe::SameFieldValue compares them. False without a default of the same kind.
[[nodiscard]] bool IsModified(const describe::Field& field, const describe::Field* default_field);

/// Writes a `value` the user edited into the field; true when it was accepted. A value the C++
/// type cannot hold (300 for a uint8_t) is refused, and the field keeps its value. So is NaN or
/// an infinity (typed as "nan" or "inf"): args travel as JSON, to saved stories, links and
/// agents, and JSON holds neither.
bool ApplyValue(const describe::Field& field, const describe::FieldValue& value,
                describe::ArgBuffers& buffers);

/// Starts the row of `field`: an ID scope for its path and a new table row.
void BeginRow(const describe::Field& field);
void EndRow();

/// The label cell of a row, left to right: the modified dot, the drag handle of a list
/// element, the label (a collapsible header for containers, default open) with the doc as its
/// tooltip, and the reset button of a modified, editable field. Returns whether the header is
/// open (always true for a plain label). Pressing reset restores the default: directly for a
/// scalar, through a structural edit for a container.
bool DrawLabelCell(const describe::Field& field, const DrawContext& ctx, const ElementSlot* slot,
                   bool header);

}  // namespace dsb::controls
