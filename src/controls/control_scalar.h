#pragma once

#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/field.h"

namespace dsb::controls {

// Editors for single values. Each draws one control at the next item width and returns true
// when it wrote a new value into the field.

/// bool: a checkbox.
bool DrawCheckbox(const describe::Field& field, describe::ArgBuffers& buffers);

/// int, uint and float: a slider when the field has a full range, else a drag box. Typed
/// values are clamped to the range and snapped to the step; the unit follows the value.
bool DrawNumber(const describe::Field& field, describe::ArgBuffers& buffers);

/// vec2: two drag boxes.
bool DrawVec2(const describe::Field& field, describe::ArgBuffers& buffers);

}  // namespace dsb::controls
