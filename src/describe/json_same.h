#pragma once

#include "dsb/base/json.h"

namespace dsb::describe::detail {

/// Whether `a` and `b` are the same JSON: as JSON's own ==, but with a NaN equal to a NaN, where
/// IEEE 754, which == follows, has it equal nothing (and != with it false as well).
[[nodiscard]] bool SameJson(const Json& a, const Json& b);

}  // namespace dsb::describe::detail
