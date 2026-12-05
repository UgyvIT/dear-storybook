#pragma once

#include <string>

#include "dsb/describe/field.h"

namespace dsb::controls {

/// The decimal places of a step: 0.05 -> 2, 0.5 -> 1, 2 -> 0; at most 6.
[[nodiscard]] int StepDecimals(double step) noexcept;

/// The printf format a number control shows `field` with: "%lld" for signed and "%llu" for
/// unsigned integers; floats and vectors with as many decimals as their step has, else "%g"
/// (the shortest form, which ImGui does not round to). The unit follows after a space
/// ("%g px"), with '%' escaped.
[[nodiscard]] std::string NumberFormat(const describe::Field& field);

/// The value change per dragged pixel: the step; else 1/200 of the range; else 1 for integers
/// and 0.1 otherwise.
[[nodiscard]] float DragSpeed(const describe::FieldMeta& meta, describe::FieldKind kind) noexcept;

/// `value` on the nearest multiple of the step counted from the minimum (or 0), rounded to the
/// step's decimals. A value past the range ends on the last step inside it, so the result is
/// always on the grid. Unchanged without a step.
[[nodiscard]] double SnapToStep(double value, const describe::FieldMeta& meta) noexcept;

}  // namespace dsb::controls
