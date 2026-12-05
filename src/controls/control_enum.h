#pragma once

#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/field.h"

namespace dsb::controls {

/// The most enumerators shown as a segmented control rather than a combo.
inline constexpr int kMaxSegments = 4;

/// enum: a segmented control (one button per enumerator, the current one in the accent) when
/// there are at most kMaxSegments and their names fit the width, else a combo. True when it
/// wrote a new value into the field.
bool DrawEnum(const describe::Field& field, describe::ArgBuffers& buffers);

}  // namespace dsb::controls
