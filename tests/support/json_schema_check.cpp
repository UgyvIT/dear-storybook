#include "support/json_schema_check.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace dsb::testing {
namespace {

constexpr std::array<std::string_view, 17> kKnownKeywords{
    "type",        "properties", "required", "additionalProperties",
    "items",       "enum",       "const",    "minimum",
    "maximum",     "minLength",  "minItems", "maxItems",
    "description", "title",      "default",  "examples",
    "$schema"};

// The length of UTF-8 text in characters (code points), as JSON Schema counts it: every byte but
// those that continue a character.
std::size_t CharacterCount(std::string_view text) {
  return static_cast<std::size_t>(std::ranges::count_if(
      text, [](char byte) { return (static_cast<unsigned char>(byte) & 0xC0U) != 0x80U; }));
}

bool HasType(const Json& value, std::string_view type) {
  if (type == "object") {
    return value.is_object();
  }
  if (type == "array") {
    return value.is_array();
  }
  if (type == "string") {
    return value.is_string();
  }
  if (type == "integer") {
    return value.is_number_integer();
  }
  if (type == "number") {
    return value.is_number();
  }
  if (type == "boolean") {
    return value.is_boolean();
  }
  return type == "null" && value.is_null();
}

// The first keyword the checker does not know anywhere in `schema`, with its pointer in the
// schema. The whole tree, sub-schemas no value reaches included (a property left out, the items
// of an empty array), so that a schema cannot rely on a rule the tests never check.
std::optional<std::string> UnknownKeyword(const Json& schema, const std::string& pointer) {
  if (!schema.is_object()) {
    return std::nullopt;  // a boolean schema; the check names anything else
  }
  for (const auto& [keyword, unused] : schema.items()) {
    if (std::ranges::find(kKnownKeywords, keyword) == kKnownKeywords.end()) {
      return std::format("at schema '{}': unsupported keyword '{}'", pointer, keyword);
    }
  }
  std::vector<std::pair<std::string, const Json*>> children;
  if (schema.contains("properties")) {
    for (const auto& [name, member] : schema.at("properties").items()) {
      children.emplace_back(std::format("{}/properties/{}", pointer, name), &member);
    }
  }
  for (const char* const keyword : {"additionalProperties", "items"}) {
    if (schema.contains(keyword)) {
      children.emplace_back(std::format("{}/{}", pointer, keyword), &schema.at(keyword));
    }
  }
  for (const auto& [child_pointer, child] : children) {
    if (std::optional<std::string> found = UnknownKeyword(*child, child_pointer)) {
      return found;
    }
  }
  return std::nullopt;
}

// Checks one schema against one value; the first problem found, with its JSON pointer.
class Checker {
 public:
  [[nodiscard]] std::optional<std::string> Check(const Json& value, const Json& schema,
                                                 const std::string& pointer) const {
    if (schema.is_boolean()) {
      return schema.get<bool>() ? std::nullopt : Problem(pointer, "no value is allowed here");
    }
    if (!schema.is_object()) {
      return Problem(pointer, "the schema is not an object");
    }
    std::optional<std::string> problem = CheckType(value, schema, pointer);
    if (!problem) {
      problem = CheckEnum(value, schema, pointer);
    }
    if (!problem) {
      problem = CheckBounds(value, schema, pointer);
    }
    if (!problem) {
      problem = CheckObject(value, schema, pointer);
    }
    if (!problem) {
      problem = CheckArray(value, schema, pointer);
    }
    return problem;
  }

 private:
  using Result = std::optional<std::string>;

  static Result Problem(const std::string& pointer, std::string_view what) {
    return std::format("at '{}': {}", pointer, what);
  }

  static Result CheckType(const Json& value, const Json& schema, const std::string& pointer) {
    if (!schema.contains("type")) {
      return std::nullopt;
    }
    const Json& type = schema.at("type");
    const bool matches =
        type.is_array()
            ? std::ranges::any_of(
                  type, [&](const Json& t) { return HasType(value, t.get<std::string>()); })
            : HasType(value, type.get<std::string>());
    if (matches) {
      return std::nullopt;
    }
    return Problem(pointer, std::format("expected type {}, got {}", type.dump(), value.dump()));
  }

  static Result CheckEnum(const Json& value, const Json& schema, const std::string& pointer) {
    if (schema.contains("enum")
        && std::ranges::find(schema.at("enum"), value) == schema.at("enum").end()) {
      return Problem(pointer,
                     std::format("{} is not one of {}", value.dump(), schema.at("enum").dump()));
    }
    if (schema.contains("const") && schema.at("const") != value) {
      return Problem(pointer, std::format("{} is not {}", value.dump(), schema.at("const").dump()));
    }
    return std::nullopt;
  }

  static Result CheckBounds(const Json& value, const Json& schema, const std::string& pointer) {
    if (value.is_number()) {
      const double number = value.get<double>();
      if (schema.contains("minimum") && number < schema.at("minimum").get<double>()) {
        return Problem(pointer, std::format("{} is below the minimum", value.dump()));
      }
      if (schema.contains("maximum") && number > schema.at("maximum").get<double>()) {
        return Problem(pointer, std::format("{} is above the maximum", value.dump()));
      }
    }
    if (value.is_string() && schema.contains("minLength")
        && CharacterCount(value.get<std::string>()) < schema.at("minLength").get<std::size_t>()) {
      return Problem(pointer, "the string is too short");
    }
    if (value.is_array() && schema.contains("minItems")
        && value.size() < schema.at("minItems").get<std::size_t>()) {
      return Problem(pointer, "too few items");
    }
    if (value.is_array() && schema.contains("maxItems")
        && value.size() > schema.at("maxItems").get<std::size_t>()) {
      return Problem(pointer, "too many items");
    }
    return std::nullopt;
  }

  [[nodiscard]] Result CheckObject(const Json& value, const Json& schema,
                                   const std::string& pointer) const {
    if (!value.is_object()) {
      return std::nullopt;
    }
    if (schema.contains("required")) {
      for (const Json& name : schema.at("required")) {
        if (!value.contains(name.get<std::string>())) {
          return Problem(
              pointer, std::format("the required member '{}' is missing", name.get<std::string>()));
        }
      }
    }
    const Json properties = schema.value("properties", Json::object());
    const Json additional = schema.value("additionalProperties", Json(true));
    for (const auto& [name, member] : value.items()) {
      const std::string member_pointer = std::format("{}/{}", pointer, name);
      const Json& member_schema = properties.contains(name) ? properties.at(name) : additional;
      if (Result problem = Check(member, member_schema, member_pointer)) {
        return problem;
      }
    }
    return std::nullopt;
  }

  [[nodiscard]] Result CheckArray(const Json& value, const Json& schema,
                                  const std::string& pointer) const {
    if (!value.is_array() || !schema.contains("items")) {
      return std::nullopt;
    }
    for (std::size_t i = 0; i < value.size(); ++i) {
      if (Result problem =
              Check(value.at(i), schema.at("items"), std::format("{}/{}", pointer, i))) {
        return problem;
      }
    }
    return std::nullopt;
  }
};

}  // namespace

::testing::AssertionResult MatchesSchema(const Json& value, const Json& schema) {
  if (const std::optional<std::string> unknown = UnknownKeyword(schema, "")) {
    return ::testing::AssertionFailure() << *unknown;
  }
  if (const std::optional<std::string> problem = Checker().Check(value, schema, "")) {
    return ::testing::AssertionFailure() << *problem << "\nvalue: " << value.dump(2);
  }
  return ::testing::AssertionSuccess();
}

}  // namespace dsb::testing
