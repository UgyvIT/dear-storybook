#include "schema_builder.h"

#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace dsb::mcp_tools::schema {
namespace {

Json Typed(std::string_view type, std::string_view description) {
  Json schema{{"type", type}};
  if (!description.empty()) {
    schema["description"] = description;
  }
  return schema;
}

}  // namespace

Json String(std::string_view description) {
  return Typed("string", description);
}

Json Integer(std::string_view description) {
  return Typed("integer", description);
}

Json IntegerFrom(long long minimum, std::string_view description) {
  Json schema = Typed("integer", description);
  schema["minimum"] = minimum;
  return schema;
}

Json IntegerBetween(long long minimum, long long maximum, std::string_view description) {
  Json schema = IntegerFrom(minimum, description);
  schema["maximum"] = maximum;
  return schema;
}

Json Number(std::string_view description) {
  return Typed("number", description);
}

Json Boolean(std::string_view description) {
  return Typed("boolean", description);
}

Json Enum(std::span<const std::string_view> values, std::string_view description) {
  Json schema = Typed("string", description);
  schema["enum"] = Json::array();
  for (const std::string_view value : values) {
    schema["enum"].push_back(value);
  }
  return schema;
}

Json ArrayOf(Json items, std::string_view description) {
  Json schema = Typed("array", description);
  schema["items"] = std::move(items);
  return schema;
}

Json AnyObject(std::string_view description) {
  return Typed("object", description);
}

Json AnyValue(std::string_view description) {
  Json schema = Json::object();
  if (!description.empty()) {
    schema["description"] = description;
  }
  return schema;
}

Json Object(std::initializer_list<Property> properties, std::string_view description) {
  Json schema = Typed("object", description);
  schema["properties"] = Json::object();
  Json required = Json::array();
  for (const Property& property : properties) {
    schema["properties"][std::string(property.name)] = property.schema;
    if (property.presence == Presence::kRequired) {
      required.push_back(property.name);
    }
  }
  if (!required.empty()) {
    schema["required"] = std::move(required);
  }
  schema["additionalProperties"] = false;
  return schema;
}

}  // namespace dsb::mcp_tools::schema
