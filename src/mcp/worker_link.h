#pragma once

// One worker process of the supervisor and the thread that reads its replies. The worker's
// stderr is relayed into this process's log line by line.

#include <chrono>
#include <functional>
#include <memory>
#include <optional>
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

  /// Sends one line to the worker's stdin. Fails with kIo once it stopped reading.
  [[nodiscard]] Expected<void> Send(std::string_view line) { return child_.WriteLine(line); }

  /// Asks the worker to finish: a line server exits once its input ends.
  void CloseInput() noexcept { child_.CloseInput(); }

  /// Waits at most `timeout` for the worker to exit; its exit code.
  [[nodiscard]] std::optional<int> Wait(std::chrono::milliseconds timeout) {
    return child_.Wait(timeout);
  }

 private:
  ChildProcess child_;
  std::jthread reader_;  // last: it uses child_
};

}  // namespace dsb::mcp
