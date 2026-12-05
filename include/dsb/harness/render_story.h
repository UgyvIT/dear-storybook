#pragma once

#include <vector>

#include <nlohmann/json.hpp>  // the request and output hold JSON values

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/core/registry.h"
#include "dsb/harness/action_log.h"
#include "dsb/harness/log_capture.h"
#include "dsb/harness/metrics.h"
#include "dsb/harness/session_config.h"
#include "dsb/image/image.h"

namespace dsb::harness {

/// One story to render once.
struct RenderRequest {
  const StoryEntry* story = nullptr;
  SessionConfig config{};
  RenderOptions options{};
  /// Overrides some of the story's args ({"label": "Save"}); null or {} keeps them.
  Json args{};
};

/// The image of a story with what it reported while being drawn.
struct RenderOutput {
  Image image;
  StoryMetrics metrics;
  std::vector<LogEntry> logs;
  std::vector<ActionRecord> actions;
  Json args;  ///< The args the story was drawn with, every field.
};

/// Renders a story once, the way snapshots, the CLI and MCP do: a fresh session, the args
/// applied, settled (RenderOptions), captured. The same request gives the same image every
/// time, whatever was rendered before it. Fails when the story cannot be set up, the args do
/// not fit its props, or a frame fails (a failed IM_ASSERT or an exception from the story).
[[nodiscard]] Expected<RenderOutput> RenderStory(const RenderRequest& request);

}  // namespace dsb::harness
