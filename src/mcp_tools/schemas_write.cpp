// Schemas of the tools that write files, offered only with --allow-write.

#include "schema_builder.h"
#include "schemas.h"

namespace dsb::mcp_tools::schemas {

using schema::kOptional;

Json AcceptBaselineInput() {
  return schema::Object(
      {{"story", StoryId()},
       {"mode", schema::String("The one mode to accept, e.g. \"light\" or \"dark,compact,150\"; "
                               "required, so that a call accepts exactly one image")}});
}

Json AcceptBaselineOutput() {
  return schema::Object(
      {{"story", schema::String()},
       {"mode", schema::String("The canonical mode")},
       {"modeId", schema::String("The baseline's file name stem")},
       {"path", schema::String("The baseline file")},
       {"hadBaseline", schema::Boolean("A baseline existed before")},
       {"changed", schema::Boolean("The file was written; false when the image was identical")},
       {"width", schema::IntegerFrom(0)},
       {"height", schema::IntegerFrom(0)}});
}

Json SaveStoryInput() {
  Json name = schema::String(
      "The new story's name, e.g. Waiting for truck: 1 to 80 bytes; its id derives from it and "
      "must be new to the component");
  name["minLength"] = 1;
  return schema::Object(
      {{"story", StoryId("The story to start from; the new story inherits its settings")},
       {"name", name},
       {"args", Args(), kOptional},
       {"apply",
        schema::Boolean("Append the code to the component's story file; default false: only "
                        "return the code"),
        kOptional}});
}

Json SaveStoryOutput() {
  return schema::Object(
      {{"storyId", schema::String("The new story's id, once the storybook is rebuilt")},
       {"name", schema::String("The name as saved, trimmed")},
       {"code", schema::String("The C++ block that declares the story")},
       {"file", schema::String("The component's story file; empty when unknown")},
       {"canApply", schema::Boolean("Appending to the file would be allowed and possible")},
       {"blockedReason", schema::String("Why not, when canApply is false")},
       {"applied", schema::Boolean("The code was appended to the file")}});
}

}  // namespace dsb::mcp_tools::schemas
