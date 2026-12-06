#pragma once

// Small builders for the JSON Schemas of tool arguments and results, so that a schema reads
// like the structure it describes:
//
//     Object({{"story", String("Story id")}, {"mode", String("Mode string"), kOptional}})

#include <initializer_list>
#include <span>
#include <string_view>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"

namespace dsb::mcp_tools::schema {

[[nodiscard]] Json String(std::string_view description = {});
[[nodiscard]] Json Integer(std::string_view description = {});
/// An integer of at least `minimum`.
[[nodiscard]] Json IntegerFrom(long long minimum, std::string_view description = {});
/// An integer from `minimum` to `maximum`.
[[nodiscard]] Json IntegerBetween(long long minimum, long long maximum,
                                  std::string_view description = {});
[[nodiscard]] Json Number(std::string_view description = {});
[[nodiscard]] Json Boolean(std::string_view description = {});
/// One of `values`.
[[nodiscard]] Json Enum(std::span<const std::string_view> values,
                        std::string_view description = {});
[[nodiscard]] Json ArrayOf(Json items, std::string_view description = {});
/// Any JSON object, its members not described further (e.g. args, a JSON Schema).
[[nodiscard]] Json AnyObject(std::string_view description = {});
/// Any JSON value.
[[nodiscard]] Json AnyValue(std::string_view description = {});

/// Whether an object member must be present.
enum class Presence { kRequired, kOptional };
inline constexpr Presence kOptional = Presence::kOptional;

/// A member of an object schema.
struct Property {
  std::string_view name;
  Json schema;
  Presence presence = Presence::kRequired;
};

/// An object with exactly these members (additionalProperties: false), in this order.
[[nodiscard]] Json Object(std::initializer_list<Property> properties,
                          std::string_view description = {});

}  // namespace dsb::mcp_tools::schema
