#pragma once

#include <cstddef>
#include <string_view>

#include <nlohmann/json.hpp>  // returns JSON values

#include "dsb/base/json.h"
#include "dsb/describe/field.h"

namespace dsb::controls {

// Structural edits change which fields exist (list elements, an optional's value), which
// invalidates the reflected tree. The controls therefore never apply them. Each function
// returns the whole args JSON after the edit, which the caller applies to a reset instance
// (ArgsInstance::Reset + ApplyJson); that rebuilds every buffer and re-reflects. Indices out
// of range leave the args as they are.

/// The args of `tree` with the value at `path` (a JSON pointer) replaced by `value`.
[[nodiscard]] Json WithValueAt(const describe::FieldTree& tree, std::string_view path, Json value);

/// The args with a new element appended to `list`: its prototype, with the list's constraints.
[[nodiscard]] Json WithElementAdded(const describe::FieldTree& tree, const describe::Field& list);

/// The args without element `index` of `list`.
[[nodiscard]] Json WithElementRemoved(const describe::FieldTree& tree, const describe::Field& list,
                                      std::size_t index);

/// The args with element `from` of `list` moved to position `to`.
[[nodiscard]] Json WithElementMoved(const describe::FieldTree& tree, const describe::Field& list,
                                    std::size_t from, std::size_t to);

/// The args with `optional` holding its prototype value (engaged) or null.
[[nodiscard]] Json WithOptionalEngaged(const describe::FieldTree& tree,
                                       const describe::Field& optional, bool engaged);

}  // namespace dsb::controls
