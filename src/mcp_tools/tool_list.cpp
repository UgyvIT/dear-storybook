// list_components and list_stories: what the storybook contains.

#include <nlohmann/json.hpp>

#include "dsb/services/dto_json.h"

#include "schemas.h"
#include "tools.h"

namespace dsb::mcp_tools {

mcp::Tool ListComponentsTool(const services::WorkbenchService& service) {
  return {.name = "list_components",
          .title = "List components",
          .description =
              "Lists the storybook's components with their docs and story counts. "
              "Start here to find the component to work on.",
          .input_schema = schemas::ListFilterInput(),
          .output_schema = schemas::ListComponentsOutput(),
          .handler = [&service](const Json& arguments) {
            const Expected<services::ListFilter> filter = services::ListFilterFromJson(arguments);
            if (!filter) {
              return mcp::ToolResult::Failure(filter.error());
            }
            return mcp::ToolResult::Success(Json(service.ListComponents(*filter)));
          }};
}

mcp::Tool ListStoriesTool(const services::WorkbenchService& service) {
  return {.name = "list_stories",
          .title = "List stories",
          .description =
              "Lists the stories: named starting states of the components. Story ids "
              "are what render, run_tests and diff take.",
          .input_schema = schemas::ListFilterInput(),
          .output_schema = schemas::ListStoriesOutput(),
          .handler = [&service](const Json& arguments) {
            const Expected<services::ListFilter> filter = services::ListFilterFromJson(arguments);
            if (!filter) {
              return mcp::ToolResult::Failure(filter.error());
            }
            return mcp::ToolResult::Success(Json(service.ListStories(*filter)));
          }};
}

}  // namespace dsb::mcp_tools
