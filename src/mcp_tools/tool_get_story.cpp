// get_story: everything needed to work with one story without reading its source.

#include <array>
#include <string>
#include <string_view>

#include "schemas.h"
#include "tool_arguments.h"
#include "tool_result.h"
#include "tools.h"

namespace dsb::mcp_tools {
namespace {

constexpr std::array<std::string_view, 1> kArguments{"story"};

}  // namespace

mcp::Tool GetStoryTool(const services::WorkbenchService& service) {
  return {.name = "get_story",
          .title = "Describe a story",
          .description =
              "Describes one story: its docs, the JSON Schema of its args (types, ranges, "
              "defaults), its initial args, a C++ snippet, sibling stories, test modes, budget "
              "and snapshot settings. Read it before rendering with changed args.",
          .input_schema = schemas::StoryInput(),
          .output_schema = schemas::StoryInfoOutput(),
          .handler = [&service](const Json& arguments) {
            const Expected<JsonObjectReader> reader =
                JsonObjectReader::Strict(arguments, kArguments);
            if (!reader) {
              return mcp::ToolResult::Failure(reader.error());
            }
            const Expected<std::string> story = RequiredId(*reader, "story");
            if (!story) {
              return mcp::ToolResult::Failure(story.error());
            }
            return ResultOf(service.GetStory(*story));
          }};
}

}  // namespace dsb::mcp_tools
