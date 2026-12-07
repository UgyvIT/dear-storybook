#include "supervisor_replies.h"

#include <cstddef>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/mcp/json_rpc.h"
#include "dsb/mcp/supervisor.h"

namespace dsb::mcp {
namespace {

// How much of a crashed worker's stderr its orphaned requests are answered with.
constexpr std::size_t kCrashTailLines = 20;

std::string Reply(const Json& id, std::string message, Json data, int code = kWorkerUnavailable) {
  return Serialize(ErrorResponse(
      RequestId::FromJson(id),
      RpcError{.code = code, .message = std::move(message), .data = std::move(data)}));
}

}  // namespace

std::string DescribeRequest(const LinePeek& peek) {
  return peek.tool.empty() ? peek.method : std::format("{} {}", peek.method, peek.tool);
}

std::string LastLines(std::string_view text, std::size_t count) {
  while (text.ends_with('\n')) {
    text.remove_suffix(1);
  }
  if (count == 0) {
    return {};
  }
  // The line break before the last `count` lines; with no more lines than that, all of them.
  std::size_t newline = text.size();
  for (std::size_t lines = 0; lines < count; ++lines) {
    newline = newline == 0 ? std::string_view::npos : text.rfind('\n', newline - 1);
    if (newline == std::string_view::npos) {
      return std::string(text);
    }
  }
  return std::string(text.substr(newline + 1));
}

std::optional<std::string> ReplayLine(std::string_view initialize) {
  Json message = Json::parse(initialize, nullptr, /*allow_exceptions=*/false);
  if (!message.is_object()) {
    return std::nullopt;
  }
  message["id"] = kReplayId;
  return message.dump();
}

std::string OrphanReply(const Json& id, std::string_view what, const WorkerExit& exit, bool asked) {
  const Json code = exit.exit_code ? Json(*exit.exit_code) : Json();
  if (asked) {
    return Reply(id, std::format("The worker was stopped before it answered {}", what),
                 Json{{"exitCode", code}});
  }
  return Reply(
      id,
      std::format("The worker crashed while serving {}; the next request starts a new one", what),
      Json{{"exitCode", code}, {"stderr", LastLines(exit.error_tail, kCrashTailLines)}});
}

std::string UnstartedReply(const Json& id, const Error& error) {
  return Reply(id, std::format("The worker could not be started: {}", error.message), nullptr);
}

std::string IdInUseReply(const Json& id, std::string_view what) {
  return Reply(id,
               std::format("The id {} is still in use by {}, not answered yet; give each request "
                           "an id of its own",
                           id.dump(), what),
               nullptr, kInvalidRequest);
}

}  // namespace dsb::mcp
