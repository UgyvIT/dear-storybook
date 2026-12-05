#pragma once

// The JSON form of the service DTOs: what `--json` prints and what MCP returns as
// structuredContent. Members are camelCase in declaration order; unset optional limits are
// left out. Requests are read strictly: unknown members and wrong types are refused with the
// member's JSON pointer, as tool arguments must be.

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/core/budget.h"
#include "dsb/core/snapshot_options.h"
#include "dsb/image/diff.h"
#include "dsb/services/dto.h"
#include "dsb/services/log_store.h"

namespace dsb {

void to_json(Json& json, const Budget& budget);
void to_json(Json& json, const SnapshotOptions& options);
/// {"code": "not_found", "message": ..., "context": ...}; the context only when present.
void to_json(Json& json, const Error& error);
/// The counts and the verdict; the diff image travels separately.
void to_json(Json& json, const DiffResult& diff);
void to_json(Json& json, const DiffOptions& options);

}  // namespace dsb

namespace dsb::harness {

void to_json(Json& json, const StoryMetrics& metrics);
void to_json(Json& json, const LogEntry& entry);
void to_json(Json& json, const ActionRecord& action);

}  // namespace dsb::harness

namespace dsb::snapshot {

/// Paths appear as strings; empty paths and an absent diff are left out.
void to_json(Json& json, const TestCaseResult& result);
/// The counts, whether the run succeeded, and every case.
void to_json(Json& json, const TestRunResult& result);

}  // namespace dsb::snapshot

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
/// The triptych appears as {"width", "height"}, like render images.
void to_json(Json& json, const DiffReport& report);
void to_json(Json& json, const BaselineResult& result);
void to_json(Json& json, const LogItem& item);
void to_json(Json& json, const LogsResult& result);
/// Every member is present; the file is a string, empty when unknown.
void to_json(Json& json, const SaveStoryResult& result);

/// {"filter": "<globs>"}; both the object and the member are optional.
[[nodiscard]] Expected<ListFilter> ListFilterFromJson(const Json& json);

}  // namespace dsb::services
