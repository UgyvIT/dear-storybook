#pragma once

#include <string_view>

#include "dsb/base/json.h"
#include "dsb/describe/field.h"

namespace dsb::describe {

/// The URI of the JSON Schema dialect DearStorybook emits.
inline constexpr std::string_view kJsonSchemaDialect =
    "https://json-schema.org/draft/2020-12/schema";

/// A JSON Schema (draft 2020-12) for the args of a props type, built from a tree reflected
/// from its default instance: those values become "default". No member is required, because
/// args are partial overrides; unknown members are rejected, as ApplyJson does.
///
/// Standard keywords: type, enum (enumerator names), minimum, maximum, multipleOf (integer
/// steps only, counted from a minimum that is a multiple of them: a decimal step is a slider
/// granularity, which binary floating point cannot check reliably, and the controls step from
/// the minimum), examples (suggested string options), items, properties, readOnly. Extensions:
/// x-dsb-cppType, x-dsb-control, x-dsb-unit, x-dsb-step, x-dsb-hidden, x-dsb-multiline.
[[nodiscard]] Json BuildJsonSchema(const FieldTree& defaults, std::string_view title,
                                   std::string_view description);

/// The schema of one field, with its annotations.
[[nodiscard]] Json BuildFieldSchema(const Field& field);

}  // namespace dsb::describe
