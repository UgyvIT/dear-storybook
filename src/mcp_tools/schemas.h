#pragma once

// The JSON Schemas of the tools: what each accepts and what its structuredContent looks like.
// The output schemas mirror the services' JSON writers (dsb/services/dto_json.h); the tests
// check every tool result against its schema, so the two cannot drift apart.

#include <string_view>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"

namespace dsb::mcp_tools::schemas {

// Shared parts.
[[nodiscard]] Json Budget();
[[nodiscard]] Json SnapshotOptions();
[[nodiscard]] Json ComponentSummary();
[[nodiscard]] Json StorySummary();
[[nodiscard]] Json Error();
[[nodiscard]] Json StoryId(std::string_view description = "Story id from list_stories");
/// Partial overrides of a story's args.
[[nodiscard]] Json Args();
[[nodiscard]] Json ImageSize(std::string_view description);
[[nodiscard]] Json Metrics();
[[nodiscard]] Json LogEntry();
[[nodiscard]] Json ActionRecord();

// Discovery.
[[nodiscard]] Json ListFilterInput();
[[nodiscard]] Json ListComponentsOutput();
[[nodiscard]] Json ListStoriesOutput();
[[nodiscard]] Json StoryInput();
[[nodiscard]] Json StoryInfoOutput();

// Drawing.
[[nodiscard]] Json RenderInput();
[[nodiscard]] Json RenderOutput();
[[nodiscard]] Json MatrixInput();
[[nodiscard]] Json MatrixOutput();

// Testing and diagnostics.
[[nodiscard]] Json RunTestsInput();
[[nodiscard]] Json RunTestsOutput();
[[nodiscard]] Json DiffInput();
[[nodiscard]] Json DiffOutput();
[[nodiscard]] Json LogsInput();
[[nodiscard]] Json LogsOutput();
[[nodiscard]] Json ReloadOutput();

// The window, offered only by builds that have it.
[[nodiscard]] Json OpenInGuiInput();
[[nodiscard]] Json OpenInGuiOutput();

// Writing, offered only with --allow-write.
[[nodiscard]] Json AcceptBaselineInput();
[[nodiscard]] Json AcceptBaselineOutput();
[[nodiscard]] Json SaveStoryInput();
[[nodiscard]] Json SaveStoryOutput();

}  // namespace dsb::mcp_tools::schemas
