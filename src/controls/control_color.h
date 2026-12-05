#pragma once

#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/field.h"

namespace dsb::controls {

/// colour: a hex box ("#RRGGBBAA") and a swatch that opens a picker with an alpha bar; a
/// transparent colour shows half over a checkerboard. True when it wrote a new value.
bool DrawColor(const describe::Field& field, describe::ArgBuffers& buffers);

}  // namespace dsb::controls
