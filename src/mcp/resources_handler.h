#pragma once

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/mcp/resource.h"

#include "method_table.h"

namespace dsb::mcp {

/// resources/list: the provider's concrete resources.
[[nodiscard]] MethodResult ListResources(const RequestContext& context,
                                         const ResourceProvider& provider);

/// resources/templates/list: the provider's URI templates.
[[nodiscard]] MethodResult ListResourceTemplates(const RequestContext& context,
                                                 const ResourceProvider& provider);

/// resources/read. An unknown URI is the protocol's resource-not-found error, whose code
/// depends on the era: kLegacyResourceNotFound (-32002) for legacy requests, kInvalidParams
/// (-32602) for stateless ones; data carries the uri either way.
[[nodiscard]] MethodResult ReadResource(const RequestContext& context,
                                        const ResourceProvider& provider);

}  // namespace dsb::mcp
