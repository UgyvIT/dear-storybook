#include "field_bounds.h"

#include <algorithm>
#include <climits>
#include <cstdint>
#include <variant>

namespace dsb::describe::detail {
namespace {

// A type limit as FieldOps::lowest and highest give it: int64 or uint64.
double AsDouble(const FieldValue& value) {
  if (const auto* signed_value = std::get_if<std::int64_t>(&value)) {
    return static_cast<double>(*signed_value);
  }
  return static_cast<double>(std::get<std::uint64_t>(value));
}

}  // namespace

FieldBounds BoundsOf(const Field& field) {
  FieldBounds bounds{.min = field.meta.min, .max = field.meta.max};
  const bool integer = field.kind == FieldKind::kInt || field.kind == FieldKind::kUInt;
  if (!integer || field.ops == nullptr || field.ops->lowest == nullptr
      || field.ops->highest == nullptr) {
    return bounds;
  }
  const double lowest = AsDouble(field.ops->lowest());
  const double highest = AsDouble(field.ops->highest());
  const bool narrow = highest < static_cast<double>(INT_MAX);
  if (narrow || lowest == 0.0) {
    bounds.min = std::max(bounds.min.value_or(lowest), lowest);
  }
  if (narrow) {
    bounds.max = std::min(bounds.max.value_or(highest), highest);
  }
  return bounds;
}

}  // namespace dsb::describe::detail
