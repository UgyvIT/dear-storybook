#include "panels/props_rows.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/strings.h"
#include "dsb/base/utf8.h"
#include "dsb/describe/detail/float_format.h"

namespace dsb::app_ui {
namespace {

// As describe::DocsRow writes them, so the panel and the Markdown docs read alike.
constexpr std::size_t kMaxDefaultCodePoints = 48;
constexpr std::string_view kSeparator = " · ";

// `text` cut to `max` code points, the last of them an ellipsis.
std::string Shorten(std::string_view text, std::size_t max) {
  if (utf8::CountCodePoints(text) <= max) {
    return std::string(text);
  }
  std::size_t offset = 0;
  for (std::size_t i = 0; i + 1 < max; ++i) {
    offset += utf8::DecodeOne(text.substr(offset)).length;
  }
  return std::string(text.substr(0, offset)) + "…";
}

// Whether `schema` admits `type`; "type" is a name or a list of names ("number", "null").
bool HasType(const Json& schema, std::string_view type) {
  const auto found = schema.find("type");
  if (found == schema.end()) {
    return false;
  }
  if (found->is_string()) {
    return found->get_ref<const std::string&>() == type;
  }
  return found->is_array() && std::ranges::any_of(*found, [type](const Json& name) {
           return name.is_string() && name.get_ref<const std::string&>() == type;
         });
}

std::string StringAt(const Json& schema, const char* key) {
  const auto found = schema.find(key);
  return found != schema.end() && found->is_string() ? found->get<std::string>() : std::string();
}

bool FlagAt(const Json& schema, const char* key) {
  const auto found = schema.find(key);
  return found != schema.end() && found->is_boolean() && found->get<bool>();
}

// What a value of the field looks like: a list's element, an optional's other alternative.
// Ranges and choices of such fields live there. The field itself for anything else.
const Json* ValueSchema(const Json& field) {
  if (HasType(field, "array") && field.contains("items")) {
    return &field.at("items");
  }
  if (const auto any_of = field.find("anyOf"); any_of != field.end() && any_of->is_array()) {
    for (const Json& alternative : *any_of) {
      if (!HasType(alternative, "null")) {
        return &alternative;
      }
    }
  }
  return &field;
}

// `key` of the field itself, else of its value schema; null when neither has it.
const Json* Find(const Json& field, const char* key) {
  if (const auto found = field.find(key); found != field.end()) {
    return &*found;
  }
  const Json& value = *ValueSchema(field);
  const auto found = value.find(key);
  return found != value.end() ? &*found : nullptr;
}

std::string Number(const Json& value) {
  return value.is_number() ? describe::detail::FormatDouble(value.get<double>()) : DumpJson(value);
}

std::string Names(const Json& values) {
  std::vector<std::string> names;
  for (const Json& value : values) {
    names.push_back(value.is_string() ? value.get<std::string>() : DumpJson(value));
  }
  return Join(names, ", ");
}

std::string RangeText(const Json& field) {
  const Json* min = Find(field, "minimum");
  const Json* max = Find(field, "maximum");
  std::string text;
  if (min != nullptr && max != nullptr) {
    text = std::format("range {}–{}", Number(*min), Number(*max));
  } else if (min != nullptr) {
    text = "min " + Number(*min);
  } else if (max != nullptr) {
    text = "max " + Number(*max);
  }
  if (const std::string unit = StringAt(field, "x-dsb-unit"); !unit.empty()) {
    text += text.empty() ? "unit " + unit : " " + unit;
  }
  return text;
}

std::string ConstraintsText(const Json& field) {
  std::vector<std::string> parts;
  if (std::string range = RangeText(field); !range.empty()) {
    parts.push_back(std::move(range));
  }
  for (const char* key : {"multipleOf", "x-dsb-step"}) {
    if (const Json* step = Find(field, key); step != nullptr) {
      parts.push_back("step " + Number(*step));
      break;
    }
  }
  if (const Json* names = Find(field, "enum"); names != nullptr && names->is_array()) {
    parts.push_back("one of: " + Names(*names));
  }
  if (const Json* examples = Find(field, "examples"); examples != nullptr && examples->is_array()) {
    parts.push_back("suggestions: " + Names(*examples));
  }
  if (const Json* length = Find(field, "minLength"); length != nullptr) {
    parts.push_back("at least " + Number(*length) + " characters");
  }
  if (const Json* length = Find(field, "maxLength"); length != nullptr) {
    parts.push_back("at most " + Number(*length) + " characters");
  }
  for (const auto& [key, word] :
       {std::pair{"x-dsb-multiline", "multiline"}, std::pair{"readOnly", "read-only"},
        std::pair{"x-dsb-hidden", "hidden"}}) {
    if (FlagAt(field, key)) {
      parts.emplace_back(word);
    }
  }
  return Join(parts, kSeparator);
}

std::string DefaultText(const Json& field) {
  const auto found = field.find("default");
  if (found == field.end()) {
    return {};
  }
  if (field.contains("properties")) {
    // A struct's members carry its values; an engaged optional struct only says it is engaged.
    return HasType(field, "null") && found->is_object() ? "{…}" : std::string();
  }
  return Shorten(DumpJson(*found), kMaxDefaultCodePoints);
}

void AddRows(std::vector<PropRow>& rows, const Json& properties, const std::string& prefix,
             int depth) {
  for (const auto& [name, field] : properties.items()) {
    rows.push_back({.name = prefix + name,
                    .type = StringAt(field, "x-dsb-cppType"),
                    .default_value = DefaultText(field),
                    .constraints = ConstraintsText(field),
                    .doc = StringAt(field, "description"),
                    .depth = depth});
    if (const auto members = field.find("properties"); members != field.end()) {
      AddRows(rows, *members, prefix + name + ".", depth + 1);
    } else if (const Json* element = ValueSchema(field);
               HasType(field, "array") && element->contains("properties")) {
      AddRows(rows, element->at("properties"), prefix + name + "[].", depth + 1);
    }
  }
}

}  // namespace

std::vector<PropRow> BuildPropRows(const Json& schema) {
  std::vector<PropRow> rows;
  if (const auto properties = schema.find("properties");
      properties != schema.end() && properties->is_object()) {
    AddRows(rows, *properties, {}, 0);
  }
  return rows;
}

}  // namespace dsb::app_ui
