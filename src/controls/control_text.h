#pragma once

#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/control_hint.h"
#include "dsb/describe/field.h"

namespace dsb::controls {

/// string: a text box (kText), a three-line box (kMultiline), or a text box with a button
/// listing the field's suggested options, free text still allowed (kSuggest). True when it
/// wrote a new value into the field; view-typed members get their text from `buffers`.
bool DrawText(const describe::Field& field, describe::ArgBuffers& buffers,
              describe::ControlHint hint);

}  // namespace dsb::controls
