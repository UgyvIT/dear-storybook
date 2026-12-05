#pragma once

#include "dsb/controls/controls.h"
#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/field.h"
#include "dsb/describe/field_value.h"

namespace dsb::controls {

/// The ImGui label of every value editor; rows push the field's path as ID scope.
inline constexpr const char* kValueId = "##value";

/// Whether `field` differs from `default_field` (the same path in the defaults tree): by value
/// for scalars, by JSON for containers. False without a default to compare with.
[[nodiscard]] bool IsModified(const describe::Field& field, const describe::Field* default_field);

/// Writes `value` into the field; true when it was accepted. A value the C++ type cannot hold
/// (300 for a uint8_t) is refused, and the field keeps its value.
bool ApplyValue(const describe::Field& field, const describe::FieldValue& value,
                describe::ArgBuffers& buffers);

/// The label cell of a row: room for the modified dot, the label (cut with an ellipsis when
/// too long, muted when read-only) and the doc as its tooltip. One frame-height item.
void DrawLabelCell(const describe::Field& field, bool modified, const ControlsOptions& options);

}  // namespace dsb::controls
