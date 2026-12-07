// get_logs: what the workbench logged recently.

#include <array>
#include <cstddef>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/base/log.h"
#include "dsb/services/dto_json.h"

#include "schemas.h"
#include "test_arguments.h"
#include "tools.h"

namespace dsb::mcp_tools {
namespace {

constexpr std::array<std::string_view, 2> kArguments{"limit", "minLevel"};

Expected<services::LogsQuery> ReadQuery(const Json& arguments) {
  const Expected<JsonObjectReader> reader = JsonObjectReader::Strict(arguments, kArguments);
  if (!reader) {
    return Unexpected(reader.error());
  }
  const Expected<long long> limit = reader->Int("limit", kDefaultLogLimit);
  if (!limit) {
    return Unexpected(limit.error());
  }
  if (*limit < 1 || *limit > kMaxLogLimit) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = std::format("'limit' must be 1 to {}", kMaxLogLimit),
                            .context = reader->PointerTo("limit")});
  }
  const Expected<std::string> level_name = reader->String("minLevel", "trace");
  if (!level_name) {
    return Unexpected(level_name.error());
  }
  const std::optional<LogLevel> level = ParseLogLevel(*level_name);
  if (!level) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = "'minLevel' must be trace, debug, info, warn or error",
                            .context = reader->PointerTo("minLevel")});
  }
  return services::LogsQuery{.limit = static_cast<std::size_t>(*limit), .min_level = *level};
}

}  // namespace

mcp::Tool GetLogsTool(const services::WorkbenchService& service) {
  return {.name = "get_logs",
          .title = "Read the server's log",
          .description =
              "Returns what the workbench logged recently (its stderr is hidden from you): "
              "refused messages, failing tools and other diagnostics. Look here when a tool "
              "behaves unexpectedly.",
          .input_schema = schemas::LogsInput(),
          .output_schema = schemas::LogsOutput(),
          .handler = [&service](const Json& arguments) {
            const Expected<services::LogsQuery> query = ReadQuery(arguments);
            if (!query) {
              return mcp::ToolResult::Failure(query.error());
            }
            return mcp::ToolResult::Success(Json(service.GetLogs(*query)));
          }};
}

}  // namespace dsb::mcp_tools
