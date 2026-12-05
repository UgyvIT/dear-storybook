#pragma once

// The JSON Schemas of the tools: what each accepts and what its structuredContent looks like.
// The output schemas mirror the services' JSON writers (dsb/services/dto_json.h); the tests
// check every tool result against its schema, so the two cannot drift apart.

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"

namespace dsb::mcp_tools::schemas {

// Shared parts.
[[nodiscard]] Json Budget();
[[nodiscard]] Json SnapshotOptions();
[[nodiscard]] Json ComponentSummary();
[[nodiscard]] Json StorySummary();

// Discovery.
[[nodiscard]] Json ListFilterInput();
[[nodiscard]] Json ListComponentsOutput();
[[nodiscard]] Json ListStoriesOutput();
[[nodiscard]] Json StoryInput();
[[nodiscard]] Json StoryInfoOutput();

}  // namespace dsb::mcp_tools::schemas
