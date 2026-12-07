#pragma once

// A supervisor serves MCP by proxy. A worker child process (the same server, started with
// other arguments) does the work, so a story that crashes takes down only the worker, and a
// rebuilt program can replace it without the client reconnecting.

#include <chrono>
#include <memory>

#include "dsb/base/expected.h"
#include "dsb/base/process.h"
#include "dsb/mcp/server.h"
#include "dsb/mcp/tool.h"
#include "dsb/mcp/transport.h"

namespace dsb::mcp {

/// The JSON-RPC error of a request whose worker is gone before answering it: it crashed, was
/// stopped, or could not be started.
inline constexpr int kWorkerUnavailable = -32000;

struct SupervisorOptions {
  /// Starts a worker: a program that serves MCP on its stdin and stdout and logs to stderr in
  /// FormatLogLine lines (other stderr lines are relayed as warnings).
  ProcessSpec worker;
  /// How long a worker that is being replaced may take to answer what it was asked before it
  /// is killed.
  std::chrono::milliseconds stop_timeout = std::chrono::seconds(30);
};

/// Serves a client through a worker process. Lines pass through unchanged both ways, except:
/// - calls of the tools added here run here (the worker should list them too, since
///   tools/list goes to the worker);
/// - lines that are not JSON-RPC messages are answered here, as Server answers them, and so
///   are requests whose id an earlier one, not yet answered, still uses (kInvalidRequest);
/// - when the worker exits unasked, every request it left unanswered gets kWorkerUnavailable
///   with the end of its stderr, and the next message starts a new worker;
/// - a new worker is first sent the client's initialize and initialized again, and its reply
///   is dropped, so a legacy session carries on.
/// The worker's stderr is relayed into this process's log, so the log outlives the workers.
class Supervisor {
 public:
  /// `info` describes the server in the replies produced here.
  Supervisor(ServerInfo info, SupervisorOptions options);
  Supervisor(const Supervisor&) = delete;
  Supervisor& operator=(const Supervisor&) = delete;
  Supervisor(Supervisor&&) = delete;
  Supervisor& operator=(Supervisor&&) = delete;
  ~Supervisor();

  /// Runs calls of `tool` here rather than in the worker. Fails as Server::AddTool does.
  [[nodiscard]] Expected<void> AddTool(Tool tool);

  /// Replaces the worker: the current one is asked to finish what it was sent (its input is
  /// closed, and it is killed after stop_timeout), then a new one is started. Meant for the
  /// tools added here, which run on Run's thread, so the client's next messages wait for it.
  /// Fails when the new worker cannot be started; the next message tries again.
  [[nodiscard]] Expected<void> RestartWorker();

  /// Serves `client` until its input ends or a reply cannot be written to it, then stops the
  /// worker as RestartWorker does. The client is read on this thread and written from the
  /// worker's reader thread too, one line at a time; StdioTransport allows that. Fails only
  /// when the client cannot be written to.
  [[nodiscard]] Expected<void> Run(Transport& client);

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace dsb::mcp
