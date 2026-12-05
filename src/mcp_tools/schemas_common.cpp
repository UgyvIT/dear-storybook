// Schemas of the parts several results share.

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

}  // namespace dsb::mcp_tools::schemas
