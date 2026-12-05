// render_matrix: one story in many modes, on one captioned contact sheet.

#include <array>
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

constexpr std::array<std::string_view, 13> kArguments{
    "story",     "modes", "themes", "accents",    "densities", "locales",     "scales",
    "viewports", "args",  "state",  "background", "columns",   "maxImageSize"};

// The most columns a sheet may have: wider sheets shrink every cell to illegibility.
constexpr long long kMaxColumns = 16;

Expected<int> ReadColumns(const JsonObjectReader& reader) {
  const Expected<long long> columns = reader.Int("columns", 0);
  if (!columns) {
    return Unexpected(columns.error());
  }
  if (*columns < 0 || *columns > kMaxColumns) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = "'columns' must be 0 (automatic) to 16",
                            .context = reader.PointerTo("columns")});
  }
  return static_cast<int>(*columns);
}

Expected<services::MatrixParams> ReadParams(const Json& arguments,
                                            const services::WorkbenchService& service) {
  const Expected<JsonObjectReader> reader = ReadArguments(arguments, kArguments);
  if (!reader) {
    return Unexpected(reader.error());
  }
  Expected<std::string> story = RequiredId(*reader, "story");
  if (!story) {
    return Unexpected(std::move(story).error());
  }
  Expected<std::vector<std::string>> modes = reader->StringArray("modes");
  if (!modes) {
    return Unexpected(std::move(modes).error());
  }
  Expected<ModeAxisLists> axes = ReadModeAxes(*reader);
  if (!axes) {
    return Unexpected(std::move(axes).error());
  }
  Expected<services::RenderSetup> setup = ReadRenderSetup(arguments, *reader);
  if (!setup) {
    return Unexpected(std::move(setup).error());
  }
  const Expected<int> columns = ReadColumns(*reader);
  if (!columns) {
    return Unexpected(columns.error());
  }
  const Expected<int> side = ReadImageSide(*reader, service.Config().mcp_image_max_side);
  if (!side) {
    return Unexpected(side.error());
  }
  return services::MatrixParams{.story = std::move(story).value(),
                                .modes = std::move(modes).value(),
                                .axes = std::move(axes).value(),
                                .setup = std::move(setup).value(),
                                .columns = *columns,
                                .max_image_side = *side};
}

}  // namespace

mcp::Tool RenderMatrixTool(const services::WorkbenchService& service) {
  return {.name = "render_matrix",
          .title = "Render a story in many modes",
          .description =
              "Draws a story in every mode of a matrix (themes, densities, scales, viewports, "
              "...) and returns one contact sheet with a caption per mode, plus each mode's "
              "metrics. A mode the story fails in is reported in its cell; the others are still "
              "drawn. Use it to check a change across modes at a glance.",
          .input_schema = schemas::MatrixInput(),
          .output_schema = schemas::MatrixOutput(),
          .handler = [&service](const Json& arguments) {
            const Expected<services::MatrixParams> params = ReadParams(arguments, service);
            if (!params) {
              return mcp::ToolResult::Failure(params.error());
            }
            const Expected<services::MatrixResult> result = service.RenderMatrix(*params);
            if (!result) {
              return mcp::ToolResult::Failure(result.error());
            }
            Expected<std::vector<mcp::ContentBlock>> images = PngBlocks({&result->sheet});
            if (!images) {
              return mcp::ToolResult::Failure(images.error());
            }
            return mcp::ToolResult::Success(Json(*result), std::move(images).value());
          }};
}

}  // namespace dsb::mcp_tools
