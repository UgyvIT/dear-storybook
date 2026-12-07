#include "dsb/describe/schema.h"

#include <cmath>
#include <cstdint>
#include <optional>
#include <span>
#include <string>

#include <nlohmann/json.hpp>

#include "dsb/describe/control_hint.h"
#include "dsb/describe/enum_traits.h"
#include "dsb/describe/json_codec.h"

namespace dsb::describe {
namespace {

constexpr std::string_view kHexColorPattern = "^#([0-9A-Fa-f]{6}|[0-9A-Fa-f]{8})$";

bool IsIntegerKind(FieldKind kind) {
  return kind == FieldKind::kInt || kind == FieldKind::kUInt;
}

// Integer fields get integer bounds (400, not 400.0) when the bound is integral.
Json Number(double value, bool integer) {
  if (integer && std::trunc(value) == value && std::abs(value) < 9.0e15) {
    return static_cast<std::int64_t>(value);
  }
  return value;
}

void AddBounds(Json& schema, const FieldMeta& meta, bool integer) {
  if (meta.min) {
    schema["minimum"] = Number(*meta.min, integer);
  }
  if (meta.max) {
    schema["maximum"] = Number(*meta.max, integer);
  }
}

Json NumberSchema(const Field& field) {
  const bool integer = IsIntegerKind(field.kind);
  Json schema{{"type", integer ? "integer" : "number"}};
  AddBounds(schema, field.meta, integer);
  if (field.kind == FieldKind::kUInt && (!field.meta.min || *field.meta.min < 0.0)) {
    schema["minimum"] = 0;
  }
  // multipleOf counts from 0 and the controls from the minimum: it is exact only where the
  // minimum is a multiple of the step. Other steps are published as x-dsb-step.
  const std::optional<double> step = field.meta.step;
  const std::optional<double> min = field.meta.min;
  if (integer && step && *step > 1.0 && std::trunc(*step) == *step
      && (!min || std::fmod(*min, *step) == 0.0)) {
    schema["multipleOf"] = Number(*step, true);
  }
  return schema;
}

Json StringSchema(const Field& field) {
  Json schema{{"type", "string"}};
  if (!field.meta.options.empty()) {
    schema["examples"] = field.meta.options;
  }
  return schema;
}

Json EnumSchema(const Field& field) {
  Json names = Json::array();
  if (field.enum_info != nullptr) {
    for (const EnumEntry& entry : field.enum_info->entries) {
      names.push_back(std::string(entry.name));
    }
  }
  return Json{{"type", "string"}, {"enum", std::move(names)}};
}

Json ColorSchema() {
  Json components{
      {"type", "array"}, {"items", {{"type", "number"}}}, {"minItems", 3}, {"maxItems", 4}};
  Json hex{{"type", "string"}, {"pattern", kHexColorPattern}};
  return Json{{"anyOf", Json::array({std::move(components), std::move(hex)})}};
}

Json Vec2Schema(const Field& field) {
  Json component{{"type", "number"}};
  AddBounds(component, field.meta, false);
  return Json{{"type", "array"}, {"items", std::move(component)}, {"minItems", 2}, {"maxItems", 2}};
}

Json ValueSchema(const Field& field);

Json ObjectSchema(std::span<const Field> members) {
  Json properties = Json::object();
  for (const Field& member : members) {
    properties[member.name] = BuildFieldSchema(member);
  }
  return Json{
      {"type", "object"}, {"properties", std::move(properties)}, {"additionalProperties", false}};
}

// Adds null to a value schema: {"type": ["number", "null"]} where that is exact, otherwise
// {"anyOf": [value, {"type": "null"}]}.
Json Nullable(Json value) {
  if (value.contains("type") && value["type"].is_string() && !value.contains("enum")) {
    value["type"] = Json::array({value["type"], "null"});
    return value;
  }
  return Json{{"anyOf", Json::array({std::move(value), Json{{"type", "null"}}})}};
}

// The type-specific keywords of a field, without annotations.
Json ValueSchema(const Field& field) {
  switch (field.kind) {
    case FieldKind::kBool:
      return Json{{"type", "boolean"}};
    case FieldKind::kInt:
    case FieldKind::kUInt:
    case FieldKind::kFloat:
      return NumberSchema(field);
    case FieldKind::kEnum:
      return EnumSchema(field);
    case FieldKind::kString:
      return StringSchema(field);
    case FieldKind::kColor:
      return ColorSchema();
    case FieldKind::kVec2:
      return Vec2Schema(field);
    case FieldKind::kGroup:
      return ObjectSchema(field.children);
    case FieldKind::kOptional:
      return Nullable(ValueSchema(ElementPrototypeOf(field)));
    case FieldKind::kList:
      return Json{{"type", "array"}, {"items", ValueSchema(ElementPrototypeOf(field))}};
  }
  return Json::object();
}

void AddExtensions(Json& schema, const Field& field) {
  schema["x-dsb-cppType"] = std::string(field.cpp_type);
  schema["x-dsb-control"] = std::string(ControlHintName(ChooseControl(field)));
  if (!field.meta.unit.empty()) {
    schema["x-dsb-unit"] = field.meta.unit;
  }
  if (field.meta.step && !schema.contains("multipleOf")) {
    schema["x-dsb-step"] = *field.meta.step;
  }
  if (field.meta.multiline) {
    schema["x-dsb-multiline"] = true;
  }
  if (field.meta.hidden) {
    schema["x-dsb-hidden"] = true;
  }
}

}  // namespace

Json BuildFieldSchema(const Field& field) {
  Json schema = Json::object();
  if (!field.meta.label.empty()) {
    schema["title"] = field.meta.label;
  }
  if (!field.meta.doc.empty()) {
    schema["description"] = field.meta.doc;
  }
  schema.update(ValueSchema(field));
  schema["default"] = FieldToJson(field);
  if (field.meta.read_only) {
    schema["readOnly"] = true;
  }
  AddExtensions(schema, field);
  return schema;
}

Json BuildJsonSchema(const FieldTree& defaults, std::string_view title,
                     std::string_view description) {
  Json schema{{"$schema", kJsonSchemaDialect}, {"title", title}};
  if (!description.empty()) {
    schema["description"] = description;
  }
  schema.update(ObjectSchema(defaults.fields));
  schema["x-dsb-cppType"] = std::string(defaults.type_name);
  return schema;
}

}  // namespace dsb::describe
