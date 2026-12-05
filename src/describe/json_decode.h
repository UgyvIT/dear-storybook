#pragma once

#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/describe/field.h"
#include "dsb/describe/field_value.h"

namespace dsb::describe::detail {

/// "'maxWidth' expects a number, got string", with the field's JSON pointer as context.
[[nodiscard]] Unexpected<Error> JsonTypeMismatch(const Field& field, std::string_view expected,
                                                 const Json& actual);

/// Converts the JSON value of a scalar field (not a group, optional or list) to the FieldValue
/// alternative its FieldOps::set expects.
[[nodiscard]] Expected<FieldValue> DecodeScalar(const Field& field, const Json& value);

}  // namespace dsb::describe::detail
