#include "dsb/describe/schema.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/describe/control_hint.h"
#include "dsb/describe/enum_traits.h"
#include "dsb/describe/json_codec.h"

#include "field_bounds.h"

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

void AddBounds(Json& schema, const detail::FieldBounds& bounds, bool integer) {
  if (bounds.min) {
    schema["minimum"] = Number(*bounds.min, integer);
  }
  if (bounds.max) {
    schema["maximum"] = Number(*bounds.max, integer);
  }
}

Json NumberSchema(const Field& field) {
  const bool integer = IsIntegerKind(field.kind);
  Json schema{{"type", integer ? "integer" : "number"}};
  AddBounds(schema, detail::BoundsOf(field), integer);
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

// The enumerator names; and the integers too where the field's value has no name (a value-
// initialized enum without a 0 enumerator, or flags combined), which it is written as.
Json EnumSchema(const Field& field) {
  Json names = Json::array();
  if (field.enum_info != nullptr) {
    for (const EnumEntry& entry : field.enum_info->entries) {
      names.push_back(std::string(entry.name));
    }
  }
  Json named{{"type", "string"}, {"enum", std::move(names)}};
  if (FieldToJson(field).is_string()) {
    return named;
  }
  return Json{{"anyOf", Json::array({std::move(named), Json{{"type", "integer"}}})}};
}

Json ColorSchema() {
  Json components{
      {"type", "array"}, {"items", {{"type", "number"}}}, {"minItems", 3}, {"maxItems", 4}};
  Json hex{{"type", "string"}, {"pattern", kHexColorPattern}};
  return Json{{"anyOf", Json::array({std::move(components), std::move(hex)})}};
}

Json Vec2Schema(const Field& field) {
  Json component{{"type", "number"}};
  AddBounds(component, detail::BoundsOf(field), false);
  return Json{{"type", "array"}, {"items", std::move(component)}, {"minItems", 2}, {"maxItems", 2}};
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

// Writes the schemas of fields. A struct that holds a list of itself, as a tree node does,
// would be expanded without end: inside its own schema, the list's items refer to it with
// $ref, and its schema is kept under the $defs of the document.
class SchemaWriter {
 public:
  Json FieldSchema(const Field& field);
  Json ObjectSchema(std::span<const Field> members);
  // Adds the definitions that $ref points at to `root`, the document's root schema.
  void AddDefinitions(Json& root) const;

 private:
  using Prototype = const Field& (*)();

  Json ValueSchema(const Field& field);
  Json ElementSchema(const Field& container);
  std::string DefinitionName(Prototype prototype, std::string_view cpp_type);

  std::vector<Prototype> expanding_{};  // the element structs whose schema is being written
  std::vector<std::pair<Prototype, std::string>> names_{};  // those referred to, by name
  Json definitions_ = Json::object();
};

Json SchemaWriter::FieldSchema(const Field& field) {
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

Json SchemaWriter::ObjectSchema(std::span<const Field> members) {
  Json properties = Json::object();
  for (const Field& member : members) {
    properties[member.name] = FieldSchema(member);
  }
  return Json{
      {"type", "object"}, {"properties", std::move(properties)}, {"additionalProperties", false}};
}

void SchemaWriter::AddDefinitions(Json& root) const {
  if (!definitions_.empty()) {
    root["$defs"] = definitions_;
  }
}

// The type-specific keywords of a field, without annotations.
Json SchemaWriter::ValueSchema(const Field& field) {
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
      return Nullable(ElementSchema(field));
    case FieldKind::kList:
      return Json{{"type", "array"}, {"items", ElementSchema(field)}};
  }
  return Json::object();
}

// A struct met again inside its own schema refers to its definition, which is the schema
// written where it was met first.
Json SchemaWriter::ElementSchema(const Field& container) {
  const Field element = ElementPrototypeOf(container);
  const Prototype prototype = container.ops->element_prototype;
  if (element.kind != FieldKind::kGroup) {
    return ValueSchema(element);
  }
  if (std::ranges::find(expanding_, prototype) != expanding_.end()) {
    return Json{{"$ref", "#/$defs/" + DefinitionName(prototype, element.cpp_type)}};
  }
  expanding_.push_back(prototype);
  Json schema = ValueSchema(element);
  expanding_.pop_back();
  for (const auto& [referred, name] : names_) {
    if (referred == prototype) {
      definitions_[name] = schema;
    }
  }
  return schema;
}

// The key of a struct under $defs: its C++ name with anything but letters, digits and '_'
// replaced, which a JSON pointer in a URI fragment would have to escape, and numbered where two
// structs share it.
std::string SchemaWriter::DefinitionName(Prototype prototype, std::string_view cpp_type) {
  for (const auto& [referred, name] : names_) {
    if (referred == prototype) {
      return name;
    }
  }
  std::string base(cpp_type);
  std::ranges::replace_if(
      base, [](char c) { return !std::isalnum(static_cast<unsigned char>(c)) && c != '_'; }, '_');
  std::string name = base;
  const auto taken = [this](const std::string& candidate) {
    return std::ranges::any_of(names_,
                               [&](const auto& entry) { return entry.second == candidate; });
  };
  for (int number = 2; taken(name); ++number) {
    name = std::format("{}_{}", base, number);
  }
  names_.emplace_back(prototype, name);
  return name;
}

}  // namespace

Json BuildFieldSchema(const Field& field) {
  SchemaWriter writer;
  Json schema = writer.FieldSchema(field);
  writer.AddDefinitions(schema);
  return schema;
}

Json BuildJsonSchema(const FieldTree& defaults, std::string_view title,
                     std::string_view description) {
  Json schema{{"$schema", kJsonSchemaDialect}, {"title", title}};
  if (!description.empty()) {
    schema["description"] = description;
  }
  SchemaWriter writer;
  schema.update(writer.ObjectSchema(defaults.fields));
  schema["x-dsb-cppType"] = std::string(defaults.type_name);
  writer.AddDefinitions(schema);
  return schema;
}

}  // namespace dsb::describe
