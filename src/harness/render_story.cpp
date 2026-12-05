#include "dsb/harness/render_story.h"

#include <memory>
#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/describe/json_codec.h"
#include "dsb/harness/story_session.h"

#include "story_metrics.h"

namespace dsb::harness {
namespace {

bool HasOverrides(const Json& args) {
  return !args.is_null() && !(args.is_object() && args.empty());
}

StoryMetrics Summarize(const std::vector<FrameMetrics>& frames, const StorySession& session,
                       const Image& image) {
  const FrameMetrics& captured = frames.back();
  return {.vertices = captured.vertices,
          .indices = captured.indices,
          .draw_commands = captured.draw_commands,
          .draw_lists = captured.draw_lists,
          .render_time_us = MedianRenderTime(frames),
          .image_width = image.Width(),
          .image_height = image.Height(),
          .warning_count = static_cast<int>(session.Logs().CountAtLeast(LogLevel::kWarn)),
          .skipped_callbacks = session.CaptureStats().skipped_callbacks};
}

}  // namespace

Expected<RenderOutput> RenderStory(const RenderRequest& request) {
  if (request.story == nullptr) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument, .message = "No story to render"});
  }
  Expected<std::unique_ptr<StorySession>> created =
      StorySession::Create(*request.story, request.config);
  if (!created) {
    return Unexpected(std::move(created).error());
  }
  StorySession& session = **created;
  if (HasOverrides(request.args)) {
    if (Expected<void> applied = session.ApplyArgsJson(request.args); !applied) {
      return Unexpected(std::move(applied).error());
    }
  }
  Expected<std::vector<FrameMetrics>> frames = session.Settle(request.options);
  if (!frames) {
    return Unexpected(std::move(frames).error());
  }
  RenderOutput output;
  output.image = session.Capture();
  output.metrics = Summarize(*frames, session, output.image);
  output.logs.assign(session.Logs().Entries().begin(), session.Logs().Entries().end());
  output.actions.assign(session.Actions().Entries().begin(), session.Actions().Entries().end());
  output.args = describe::ToJson(session.Args().Reflect());
  return output;
}

}  // namespace dsb::harness
