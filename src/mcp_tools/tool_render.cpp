// render: one story drawn once, with its image.

#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/services/dto_json.h"

#include "image_content.h"
#include "render_arguments.h"
#include "schemas.h"
#include "tool_arguments.h"
#include "tools.h"

namespace dsb::mcp_tools {
namespace {

constexpr std::array<std::string_view, 7> kArguments{
    "story", "args", "mode", "viewport", "state", "background", "maxImageSize"};

Expected<services::RenderParams> ReadParams(const Json& arguments,
                                            const services::WorkbenchService& service) {
  const Expected<JsonObjectReader> reader = JsonObjectReader::Strict(arguments, kArguments);
  if (!reader) {
    return Unexpected(reader.error());
  }
  Expected<std::string> story = RequiredId(*reader, "story");
  if (!story) {
    return Unexpected(std::move(story).error());
  }
  Expected<std::string> mode = reader->String("mode", "");
  if (!mode) {
    return Unexpected(std::move(mode).error());
  }
  Expected<services::RenderSetup> setup = ReadRenderSetup(arguments, *reader);
  if (!setup) {
    return Unexpected(std::move(setup).error());
  }
  Expected<std::string> viewport = reader->String("viewport", "");
  if (!viewport) {
    return Unexpected(std::move(viewport).error());
  }
  setup->viewport = std::move(viewport).value();
  const Expected<int> side = ReadImageSide(*reader, service.Config().mcp_image_max_side);
  if (!side) {
    return Unexpected(side.error());
  }
  return services::RenderParams{.story = std::move(story).value(),
                                .mode = std::move(mode).value(),
                                .setup = std::move(setup).value(),
                                .max_image_side = *side};
}

}  // namespace

mcp::Tool RenderTool(const services::WorkbenchService& service) {
  return {.name = "render",
          .title = "Render a story",
          .description =
              "Draws a story deterministically and returns its image with metrics, logs, "
              "actions and the args it was drawn with. Change args, mode, viewport, forced "
              "states or background to see a variant; the same arguments always give the same "
              "image.",
          .input_schema = schemas::RenderInput(),
          .output_schema = schemas::RenderOutput(),
          .handler = [&service](const Json& arguments) {
            const Expected<services::RenderParams> params = ReadParams(arguments, service);
            if (!params) {
              return mcp::ToolResult::Failure(params.error());
            }
            const Expected<services::RenderResult> result = service.Render(*params);
            if (!result) {
              return mcp::ToolResult::Failure(result.error());
            }
            Expected<std::vector<mcp::ContentBlock>> images = PngBlocks({&result->image});
            if (!images) {
              return mcp::ToolResult::Failure(images.error());
            }
            return mcp::ToolResult::Success(Json(*result), std::move(images).value());
          }};
}

}  // namespace dsb::mcp_tools
