#include "resources_handler.h"

#include <string>
#include <utility>
#include <vector>

#include "dsb/base/base64.h"
#include "dsb/mcp/protocol.h"

#include "params.h"
#include "rpc_errors.h"
#include "wire_json.h"

namespace dsb::mcp {
namespace {

Json ResourceJson(const Resource& resource) {
  Json json = Json::object();
  json["uri"] = resource.uri;
  json["name"] = resource.name;
  SetIfNotEmpty(json, "title", resource.title);
  SetIfNotEmpty(json, "description", resource.description);
  SetIfNotEmpty(json, "mimeType", resource.mime_type);
  return json;
}

Json TemplateJson(const ResourceTemplate& resource_template) {
  Json json = Json::object();
  json["uriTemplate"] = resource_template.uri_template;
  json["name"] = resource_template.name;
  SetIfNotEmpty(json, "title", resource_template.title);
  SetIfNotEmpty(json, "description", resource_template.description);
  SetIfNotEmpty(json, "mimeType", resource_template.mime_type);
  return json;
}

Json ContentsJson(const ResourceContents& contents) {
  Json json = Json::object();
  json["uri"] = contents.uri;
  SetIfNotEmpty(json, "mimeType", contents.mime_type);
  if (contents.binary) {
    json["blob"] = base64::Encode(contents.blob);
  } else {
    json["text"] = contents.text;
  }
  return json;
}

RpcError ReadError(const RequestContext& context, const std::string& uri, const Error& error) {
  if (error.code != ErrorCode::kNotFound) {
    return ToRpcError(error);
  }
  return RpcError{.code = context.IsStateless() ? kInvalidParams : kLegacyResourceNotFound,
                  .message = error.message.empty() ? "Resource not found" : error.message,
                  .data = {{"uri", uri}}};
}

}  // namespace

MethodResult ListResources(const RequestContext& context, const ResourceProvider& provider) {
  if (Expected<void, RpcError> cursor = RejectCursor(context); !cursor) {
    return Unexpected(std::move(cursor).error());
  }
  Json list = Json::array();
  for (const Resource& resource : provider.List()) {
    list.push_back(ResourceJson(resource));
  }
  return Json{{"resources", std::move(list)}};
}

MethodResult ListResourceTemplates(const RequestContext& context,
                                   const ResourceProvider& provider) {
  if (Expected<void, RpcError> cursor = RejectCursor(context); !cursor) {
    return Unexpected(std::move(cursor).error());
  }
  Json list = Json::array();
  for (const ResourceTemplate& resource_template : provider.Templates()) {
    list.push_back(TemplateJson(resource_template));
  }
  return Json{{"resourceTemplates", std::move(list)}};
}

MethodResult ReadResource(const RequestContext& context, const ResourceProvider& provider) {
  return ReadResource(context, [&provider](std::string_view uri) { return provider.Read(uri); });
}

MethodResult ReadResource(const RequestContext& context, const ResourceReader& read) {
  Expected<std::string, RpcError> uri = RequiredString(context, "uri");
  if (!uri) {
    return Unexpected(std::move(uri).error());
  }
  const Expected<std::vector<ResourceContents>> contents = read(*uri);
  if (!contents) {
    return Unexpected(ReadError(context, *uri, contents.error()));
  }
  Json list = Json::array();
  for (const ResourceContents& item : *contents) {
    list.push_back(ContentsJson(item));
  }
  return Json{{"contents", std::move(list)}};
}

}  // namespace dsb::mcp
