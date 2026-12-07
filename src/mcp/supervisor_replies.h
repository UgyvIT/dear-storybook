#pragma once

// What the supervisor says itself: the errors of requests its worker cannot answer, and the
// lines it replays to a new worker.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include "dsb/base/error.h"
#include "dsb/base/json.h"
#include "dsb/mcp/line_peek.h"

#include "worker_link.h"

namespace dsb::mcp {

/// The id a new worker is sent the client's initialize under; the reply to it is dropped.
inline constexpr std::string_view kReplayId = "dearstorybook-supervisor/replay";

/// The client's initialized notification, replayed after initialize.
inline constexpr std::string_view kInitializedLine =
    R"({"jsonrpc":"2.0","method":"notifications/initialized"})";

/// "tools/call render" for a tool call, the method otherwise: for logs and errors.
[[nodiscard]] std::string DescribeRequest(const LinePeek& peek);

/// The last `count` lines of `text`, without a final line break.
[[nodiscard]] std::string LastLines(std::string_view text, std::size_t count);

/// The client's initialize request with kReplayId as its id; nullopt if it is not an object.
[[nodiscard]] std::optional<std::string> ReplayLine(std::string_view initialize);

/// The kWorkerUnavailable reply to request `id` (`what`, as DescribeRequest gives it) that the
/// worker left unanswered: it was stopped on purpose (`asked`), or it crashed, when the reply
/// carries the end of its stderr.
[[nodiscard]] std::string OrphanReply(const Json& id, std::string_view what, const WorkerExit& exit,
                                      bool asked);

/// The kWorkerUnavailable reply to request `id` when no worker could be started.
[[nodiscard]] std::string UnstartedReply(const Json& id, const Error& error);

/// The kInvalidRequest reply to request `id` while `what` (as DescribeRequest gives it), sent
/// with the same id, is not answered yet: the client could not tell the replies apart.
[[nodiscard]] std::string IdInUseReply(const Json& id, std::string_view what);

}  // namespace dsb::mcp
