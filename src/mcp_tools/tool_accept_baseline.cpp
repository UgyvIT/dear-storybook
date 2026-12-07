// accept_baseline: record how a story looks now as its baseline in one mode.

#include <array>
#include <string>
#include <string_view>
#include <utility>

#include "schemas.h"
#include "tool_arguments.h"
#include "tool_result.h"
#include "tools.h"

namespace dsb::mcp_tools {
namespace {

constexpr std::array<std::string_view, 2> kArguments{"story", "mode"};

Expected<services::AcceptBaselineParams> ReadParams(const Json& arguments) {
  const Expected<JsonObjectReader> reader = JsonObjectReader::Strict(arguments, kArguments);
  if (!reader) {
    return Unexpected(reader.error());
  }
  Expected<std::string> story = RequiredId(*reader, "story");
  if (!story) {
    return Unexpected(std::move(story).error());
  }
  Expected<std::string> mode = RequiredId(*reader, "mode");
  if (!mode) {
    return Unexpected(std::move(mode).error());
  }
  return services::AcceptBaselineParams{.story = std::move(story).value(),
                                        .mode = std::move(mode).value()};
}

}  // namespace

mcp::Tool AcceptBaselineTool(const services::WorkbenchService& service) {
  return {.name = "accept_baseline",
          .title = "Accept a baseline",
          .description =
              "Records how a story looks now in one mode as its baseline: the image its snapshot "
              "test compares with from now on. It replaces the old baseline, so use it only for "
              "a change you have inspected with diff and the user wants. An identical image is "
              "not rewritten.",
          .input_schema = schemas::AcceptBaselineInput(),
          .output_schema = schemas::AcceptBaselineOutput(),
          .annotations = {.read_only = false, .destructive = true, .idempotent = true},
          .handler = [&service](const Json& arguments) {
            const Expected<services::AcceptBaselineParams> params = ReadParams(arguments);
            if (!params) {
              return mcp::ToolResult::Failure(params.error());
            }
            return ResultOf(service.AcceptBaseline(*params));
          }};
}

}  // namespace dsb::mcp_tools
