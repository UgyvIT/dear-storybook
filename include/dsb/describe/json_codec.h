#pragma once

#include <cstdint>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/describe/field.h"

namespace dsb::describe {

class ArgBuffers;

// Args as JSON: the exchange format of deep links, the CLI, MCP and stored overrides.
//
//   bool -> true/false          int, uint -> integer        float -> number (shortest form)
//   enum -> enumerator name     string -> string            colour -> [r, g, b, a]
//   vec2 -> [x, y]              group -> object             optional -> value or null
//   list -> array
//
// Input is more lenient: integral numbers such as 3.0 are accepted for integer fields, enum
// fields also take their integer value, and colours also take "#RRGGBB" / "#RRGGBBAA".

/// The JSON value of one field, including its children.
[[nodiscard]] Json FieldToJson(const Field& field);

/// Whether two fields hold the same value, children included: what "changed" means for diffs,
/// snippets and the controls' marks. Unlike comparing their JSON, a NaN equals a NaN and
/// differs from any number.
[[nodiscard]] bool SameFieldValue(const Field& a, const Field& b);

/// All fields as one object, in declaration order.
[[nodiscard]] Json ToJson(const FieldTree& tree);

/// Only the fields whose value differs from `defaults` (a tree of the same props type). Groups
/// appear as partial objects; optionals and lists, when changed, appear whole.
[[nodiscard]] Json ToJsonDiff(const FieldTree& current, const FieldTree& defaults);

/// Whether `partial` overrides anything: false for null, which stands for no args at all, and
/// for an empty object. Callers that take either skip ApplyJson, which refuses null.
[[nodiscard]] bool HasOverrides(const Json& partial) noexcept;

/// Applies a partial override: members missing from `partial` keep their value. A list is
/// replaced as a whole (each element starts value-initialized), null resets an optional, and
/// an object updates an optional's existing value. The tree must have been reflected with the
/// same `buffers`; its structure is kept in step with the props.
///
/// Fails on unknown fields (with the closest name), wrong JSON types, values that do not fit
/// the C++ type, unknown enumerators and, unless `read_only` is kSet, read-only fields given a
/// value other than the one they had before the call (in a list rebuilt from new elements, the
/// one at the same index; for an element past the old end, a new element's); the error context
/// is the JSON pointer of the offending member. A failed call may have applied earlier members,
/// so callers restore the instance, as ArgsInstance::ApplyJson does.
enum class ReadOnly : std::uint8_t {
  kRefuse,  ///< Args from a user, a link or a client: changing a read-only field is an error.
  kSet,     ///< The props' own values coming back, as a structural edit of the controls has them.
};
[[nodiscard]] Expected<void> ApplyJson(FieldTree& tree, const Json& partial, ArgBuffers& buffers,
                                       ReadOnly read_only = ReadOnly::kRefuse);

}  // namespace dsb::describe
