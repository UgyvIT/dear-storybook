// diff: one story compared with its baseline, as a picture.

#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/image/image.h"
#include "dsb/image/ops.h"
#include "dsb/services/dto_json.h"

#include "image_content.h"
#include "schemas.h"
#include "tool_arguments.h"
#include "tools.h"

namespace dsb::mcp_tools {
namespace {

constexpr std::array<std::string_view, 2> kArguments{"story", "mode"};

Expected<services::DiffParams> ReadParams(const Json& arguments) {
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
  return services::DiffParams{.story = std::move(story).value(), .mode = std::move(mode).value()};
}

}  // namespace

mcp::Tool DiffTool(const services::WorkbenchService& service) {
  return {.name = "diff",
          .title = "Compare with the baseline",
          .description =
              "Draws a story as its snapshot test does and compares it with its baseline: pixel "
              "counts, the changed region, whether it passes the story's tolerance, and one "
              "image with baseline, actual and diff side by side. Use it to judge whether a "
              "visual change is intended.",
          .input_schema = schemas::DiffInput(),
          .output_schema = schemas::DiffOutput(),
          .handler = [&service](const Json& arguments) {
            const Expected<services::DiffParams> params = ReadParams(arguments);
            if (!params) {
              return mcp::ToolResult::Failure(params.error());
            }
            const Expected<services::DiffReport> report = service.Diff(*params);
            if (!report) {
              return mcp::ToolResult::Failure(report.error());
            }
            // At its full size the triptych of a large story is wider than clients take.
            const Image shown =
                DownscaleToFit(report->triptych, service.Config().mcp_image_max_side);
            Expected<std::vector<mcp::ContentBlock>> images = PngBlocks({&shown});
            if (!images) {
              return mcp::ToolResult::Failure(images.error());
            }
            return mcp::ToolResult::Success(Json(*report), std::move(images).value());
          }};
}

}  // namespace dsb::mcp_tools
