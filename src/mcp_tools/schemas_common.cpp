// Schemas of the parts several results share.

#include <array>
#include <string_view>

#include "schema_builder.h"
#include "schemas.h"

namespace dsb::mcp_tools::schemas {

using schema::kOptional;

Json Budget() {
  return schema::Object({{"maxRenderMs", schema::Number("Render time limit"), kOptional},
                         {"maxVertices", schema::Integer("Vertex limit"), kOptional},
                         {"maxDrawCommands", schema::Integer("Draw command limit"), kOptional}},
                        "The story's performance budget; limits that are not set are left out");
}

Json SnapshotOptions() {
  return schema::Object(
      {{"skip", schema::Boolean("The story is never compared with a baseline")},
       {"skipReason", schema::String(), kOptional},
       {"threshold", schema::Number("Per-pixel colour distance, 0 (exact) to 1"), kOptional},
       {"maxDiffRatio", schema::Number("Share of pixels allowed to differ"), kOptional},
       {"maxDiffPixels", schema::Integer("Number of pixels allowed to differ"), kOptional}},
      "The story's snapshot settings over the project's defaults");
}

Json ComponentSummary() {
  return schema::Object({{"id", schema::String("Component id, e.g. display-status-badge")},
                         {"title", schema::String("Category path and name")},
                         {"category", schema::String()},
                         {"name", schema::String()},
                         {"doc", schema::String("Markdown")},
                         {"storyCount", schema::IntegerFrom(0)}});
}

Json StorySummary() {
  return schema::Object({{"id", schema::String("Story id, e.g. display-status-badge--default")},
                         {"component", schema::String("The component's id")},
                         {"name", schema::String()},
                         {"hasPlay", schema::Boolean("The story has an interaction script")}});
}

Json StoryId(std::string_view description) {
  return schema::String(description);
}

Json Args() {
  return schema::AnyObject(
      "Props to change, as get_story's schema describes them; the rest keep the story's values");
}

Json Error() {
  return schema::Object(
      {{"code", schema::String("e.g. not_found, invalid_argument")},
       {"message", schema::String("What went wrong and how to correct it")},
       {"context", schema::String("The offending id, path or JSON pointer"), kOptional}});
}

Json ImageSize(std::string_view description) {
  return schema::Object({{"width", schema::IntegerFrom(0)}, {"height", schema::IntegerFrom(0)}},
                        description);
}

Json Metrics() {
  return schema::Object(
      {{"vertices", schema::IntegerFrom(0, "Of the captured frame")},
       {"indices", schema::IntegerFrom(0)},
       {"drawCommands", schema::IntegerFrom(0)},
       {"drawLists", schema::IntegerFrom(0)},
       {"renderTimeUs", schema::IntegerFrom(0, "Median wall-clock time of the render function")},
       {"imageWidth", schema::IntegerFrom(0, "Full size, before any scaling")},
       {"imageHeight", schema::IntegerFrom(0)},
       {"warningCount", schema::IntegerFrom(0, "Log entries at warn level or above")},
       {"skippedCallbacks",
        schema::IntegerFrom(0, "Custom draw callbacks the software renderer cannot run")}});
}

Json LogEntry() {
  constexpr std::array<std::string_view, 5> kLevels{"trace", "debug", "info", "warn", "error"};
  constexpr std::array<std::string_view, 4> kSources{"imgui-error", "imgui-assert", "story",
                                                     "harness"};
  return schema::Object({{"level", schema::Enum(kLevels)},
                         {"source", schema::Enum(kSources)},
                         {"message", schema::String()},
                         {"frame", schema::Integer()}});
}

Json ActionRecord() {
  return schema::Object({{"name", schema::String("What the story reported, e.g. clicked")},
                         {"payload", schema::String()},
                         {"frame", schema::Integer()},
                         {"time", schema::Number("Story time in seconds")}});
}

}  // namespace dsb::mcp_tools::schemas
