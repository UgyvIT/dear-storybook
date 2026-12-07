#include "wire_json.h"

#include <string>

#include "dsb/base/base64.h"

namespace dsb::mcp {

Json ContentBlockJson(const ContentBlock& block) {
  Json json = Json::object();
  if (block.type == ContentBlock::Type::kImage) {
    json["type"] = "image";
    json["data"] = base64::Encode(block.data);
    json["mimeType"] = block.mime_type;
  } else {
    json["type"] = "text";
    json["text"] = block.text;
  }
  return json;
}

Json ErrorJson(const Error& error) {
  Json json = Json::object();
  json["code"] = ErrorCodeName(error.code);
  json["message"] = error.message;
  SetIfNotEmpty(json, "context", error.context);
  return json;
}

void SetIfNotEmpty(Json& object, std::string_view key, const std::string& value) {
  if (!value.empty()) {
    object[std::string(key)] = value;
  }
}

}  // namespace dsb::mcp
