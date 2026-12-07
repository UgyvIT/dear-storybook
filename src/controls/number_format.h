#pragma once

#include <cmath>
#include <limits>
#include <optional>
#include <string>

#include "dsb/describe/field.h"

namespace dsb::controls {

/// The decimal places of a step: 0.05 -> 2, 0.5 -> 1, 2 -> 0; at most 6.
[[nodiscard]] int StepDecimals(double step) noexcept;

/// The decimals of the values on the grid of a step counted from the minimum: the step's or the
/// minimum's, whichever are more (0.05 + 0.1 is 0.15). Nullopt without a step, and when the
/// step or the minimum has more decimals than the six kept (2.5e-7, 2.5e-6): rounded to six,
/// the values would fall onto one another or off the grid.
[[nodiscard]] std::optional<int> GridDecimals(const describe::FieldMeta& meta);

/// The printf format a number control shows `field` with: "%lld" for signed and "%llu" for
/// unsigned integers; floats and vectors with the decimals of their grid (GridDecimals), else
/// "%g" (the shortest form; the controls keep ImGui from rounding to it). The unit follows after a
/// space ("%g px"), with '%' escaped.
[[nodiscard]] std::string NumberFormat(const describe::Field& field);

/// The value change per dragged pixel: the step; else 1/200 of the range, if a slider could show
/// it (describe::SliderCanShow); else 1 for integers and 0.1 otherwise. A step or range whose
/// speed would not fit in a float is passed over.
[[nodiscard]] float DragSpeed(const describe::FieldMeta& meta, describe::FieldKind kind) noexcept;

/// `value` on the nearest multiple of the step counted from the minimum (or 0), rounded to the
/// decimals of the step or the minimum, whichever are more (but not for a step finer than 6
/// decimals). A value past the range, or past `lowest` and `highest` (what the field's
/// type holds), ends on the last step inside them, so the result is always on the grid.
/// Unchanged without a step.
[[nodiscard]] double SnapToStep(double value, const describe::FieldMeta& meta,
                                double lowest = -std::numeric_limits<double>::infinity(),
                                double highest = std::numeric_limits<double>::infinity()) noexcept;

/// `value` rounded to the nearest integer of type `T`, held to its limits: a bound or a step
/// beyond what `T` can hold ends on the limit (std::llround would be undefined there). NaN
/// gives 0.
template <class T>
[[nodiscard]] T RoundToInteger(double value) noexcept {
  static_assert(std::numeric_limits<T>::is_integer);
  if (std::isnan(value)) {
    return T{};
  }
  const double rounded = std::round(value);
  // As doubles the lowest value is exact (-2^63 or 0), while the maximum rounds up to 2^63 or
  // 2^64, the first value past the range.
  const auto lowest = static_cast<double>(std::numeric_limits<T>::lowest());
  const auto past_max = static_cast<double>(std::numeric_limits<T>::max());
  if (rounded <= lowest) {
    return std::numeric_limits<T>::lowest();
  }
  if (rounded >= past_max) {
    return std::numeric_limits<T>::max();
  }
  return static_cast<T>(rounded);
}

}  // namespace dsb::controls
