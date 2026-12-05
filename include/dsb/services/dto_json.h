#pragma once

// The JSON form of the service DTOs: what `--json` prints and what MCP returns as
// structuredContent. Members are camelCase in declaration order; unset optional limits are
// left out. Requests are read strictly: unknown members and wrong types are refused with the
// member's JSON pointer, as tool arguments must be.

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/core/budget.h"
#include "dsb/core/snapshot_options.h"
#include "dsb/services/dto.h"

namespace dsb {

void to_json(Json& json, const Budget& budget);
void to_json(Json& json, const SnapshotOptions& options);
/// {"code": "not_found", "message": ..., "context": ...}; the context only when present.
void to_json(Json& json, const Error& error);

}  // namespace dsb

namespace dsb::harness {

void to_json(Json& json, const StoryMetrics& metrics);
void to_json(Json& json, const LogEntry& entry);
void to_json(Json& json, const ActionRecord& action);

}  // namespace dsb::harness

namespace dsb::services {

void to_json(Json& json, const ComponentSummary& summary);
void to_json(Json& json, const ListComponentsResult& result);
void to_json(Json& json, const StorySummary& summary);
void to_json(Json& json, const ListStoriesResult& result);
void to_json(Json& json, const StoryInfo& info);
/// The image appears as {"width", "height"}; its pixels travel separately (a file, an MCP
/// image block).
void to_json(Json& json, const RenderResult& result);
void to_json(Json& json, const MatrixCell& cell);
void to_json(Json& json, const MatrixResult& result);

/// {"filter": "<globs>"}; both the object and the member are optional.
[[nodiscard]] Expected<ListFilter> ListFilterFromJson(const Json& json);

}  // namespace dsb::services
