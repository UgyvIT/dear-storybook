#pragma once

#include <optional>

#include "dsb/describe/field.h"

namespace dsb::describe::detail {

/// The bounds a numeric field's values keep to, as the schema and the docs state them.
struct FieldBounds {
  std::optional<double> min{};
  std::optional<double> max{};
};

/// The field's range, narrowed to what its C++ type holds: an unsigned type starts at 0, and a
/// type narrower than int ends at its own limits, which a value can plausibly cross. The limits
/// of int and wider types are left out: no prop comes near them, and they would crowd the docs.
[[nodiscard]] FieldBounds BoundsOf(const Field& field);

}  // namespace dsb::describe::detail
