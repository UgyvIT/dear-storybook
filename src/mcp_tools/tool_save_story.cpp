// save_story: keep a story's changed args as a new story of its component.

#include <array>
#include <string>
#include <string_view>
#include <utility>

#include "render_arguments.h"
#include "schemas.h"
#include "tool_arguments.h"
#include "tool_result.h"
#include "tools.h"

namespace dsb::mcp_tools {
namespace {

constexpr std::array<std::string_view, 4> kArguments{"story", "name", "args", "apply"};

Expected<services::SaveStoryParams> ReadParams(const Json& arguments) {
  const Expected<JsonObjectReader> reader = JsonObjectReader::Strict(arguments, kArguments);
  if (!reader) {
    return Unexpected(reader.error());
  }
  Expected<std::string> story = RequiredId(*reader, "story");
  if (!story) {
    return Unexpected(std::move(story).error());
  }
  Expected<std::string> name = reader->RequiredString("name");
  if (!name) {
    return Unexpected(std::move(name).error());
  }
  Expected<Json> args = ReadArgs(arguments, *reader);
  if (!args) {
    return Unexpected(std::move(args).error());
  }
  const Expected<bool> apply = reader->Bool("apply", false);
  if (!apply) {
    return Unexpected(apply.error());
  }
  return services::SaveStoryParams{.story = std::move(story).value(),
                                   .name = std::move(name).value(),
                                   .args = std::move(args).value(),
                                   .apply = *apply};
}

}  // namespace

mcp::Tool SaveStoryTool(const services::WorkbenchService& service) {
  return {.name = "save_story",
          .title = "Save args as a new story",
          .description =
              "Turns a story with changed args into a new story of the same component. Returns "
              "the C++ code that declares it; with apply, also appends the code to the "
              "component's story file (only under the project's storiesDir). Rebuild the "
              "storybook to load the new story. Without apply nothing is written, so the code "
              "can be shown to the user first.",
          .input_schema = schemas::SaveStoryInput(),
          .output_schema = schemas::SaveStoryOutput(),
          .annotations = {.read_only = false, .destructive = false, .idempotent = false},
          .handler = [&service](const Json& arguments) {
            const Expected<services::SaveStoryParams> params = ReadParams(arguments);
            if (!params) {
              return mcp::ToolResult::Failure(params.error());
            }
            return ResultOf(service.SaveStory(*params));
          }};
}

}  // namespace dsb::mcp_tools
