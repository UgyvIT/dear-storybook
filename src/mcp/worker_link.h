#pragma once

// One worker process of the supervisor, the thread that writes its input and the thread that
// reads its replies. The worker's stderr is relayed into this process's log line by line.

#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

#include "dsb/base/expected.h"
#include "dsb/base/log.h"
#include "dsb/base/process.h"

namespace dsb::mcp {

/// How a worker ended.
struct WorkerExit {
  std::optional<int> exit_code{};  ///< nullopt when it closed stdout but would not exit
  std::string error_tail{};        ///< the end of its stderr
};

/// Where a worker's stderr line goes in this process's log: a line as FormatLogLine writes it
/// keeps its level and category, any other line (a crash message, sanitizer output) becomes a
/// warning of category "worker".
struct RelayedLogLine {
  LogLevel level = LogLevel::kWarn;
  std::string category{};
  std::string message{};

  bool operator==(const RelayedLogLine&) const = default;
};

[[nodiscard]] RelayedLogLine ParseWorkerLogLine(std::string_view line);

class WorkerLink {
  struct Key {
    explicit Key() = default;
  };

 public:
  /// Receives each stdout line, on the reader thread.
  using LineHandler = std::function<void(std::string_view line)>;
  /// Called once on the reader thread when stdout closes, after every line was handed over.
  using ExitHandler = std::function<void(const WorkerExit& exit)>;

  /// Starts a worker. Fails as ChildProcess::Spawn does.
  [[nodiscard]] static Expected<std::unique_ptr<WorkerLink>> Start(const ProcessSpec& spec,
                                                                   LineHandler on_line,
                                                                   ExitHandler on_exit);

  /// For Start only, which alone can make a Key.
  WorkerLink(Key /*key*/, ChildProcess child) noexcept : child_(std::move(child)) {}

  WorkerLink(const WorkerLink&) = delete;
  WorkerLink& operator=(const WorkerLink&) = delete;
  WorkerLink(WorkerLink&&) = delete;
  WorkerLink& operator=(WorkerLink&&) = delete;
  /// Kills a running worker, then waits for the reader, which still reports the exit.
  ~WorkerLink();

  [[nodiscard]] int Id() const noexcept { return child_.Id(); }

  /// Queues one line for the worker's stdin. A thread of the link writes the queue in order, so
  /// the caller never waits for a worker that reads no more, busy or hung. Once the worker
  /// cannot be written to (it exited), the rest is dropped: its exit answers their requests.
  void Send(std::string line);

  /// Asks the worker to finish once every queued line is written: a line server exits once its
  /// input ends.
  void CloseInput();

  /// Waits at most `timeout` for the worker to exit; its exit code.
  [[nodiscard]] std::optional<int> Wait(std::chrono::milliseconds timeout) {
    return child_.Wait(timeout);
  }

 private:
  void WriteQueued(const std::stop_token& stop);

  ChildProcess child_;
  std::mutex queue_mutex_;
  std::condition_variable_any queue_changed_;
  std::deque<std::string> queue_;  // lines not yet written, under queue_mutex_
  bool closing_ = false;           // CloseInput was called; under queue_mutex_
  bool unwritable_ = false;        // a write failed; under queue_mutex_
  std::jthread writer_;            // the threads last: they use the members above
  std::jthread reader_;
};

}  // namespace dsb::mcp
