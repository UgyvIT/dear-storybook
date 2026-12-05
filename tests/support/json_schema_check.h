#pragma once

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"

namespace dsb::testing {

/// Checks `value` against the JSON Schema `schema`, as MCP clients check structuredContent
/// against a tool's outputSchema:
///
///     EXPECT_TRUE(MatchesSchema(result["structuredContent"], tool["outputSchema"]));
///
/// Supports the subset of JSON Schema the project's schemas use: type (a name or a list),
/// properties, required, additionalProperties (true, false or a schema), items, enum, const,
/// minimum, maximum, minLength, minItems, maxItems, and the annotations description, title,
/// default and examples. Any other keyword fails the check, so a schema cannot rely on a rule
/// the tests do not verify. The failure names the JSON pointer of the offending value.
[[nodiscard]] ::testing::AssertionResult MatchesSchema(const Json& value, const Json& schema);

}  // namespace dsb::testing
