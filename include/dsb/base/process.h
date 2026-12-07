#pragma once

// Child processes: run a command to completion, talk to one line by line over pipes, or start
// one detached. POSIX and Win32 implement the same contract; on the web every call fails with
// kUnsupported.
//
// A program without a directory separator is looked up on PATH; one with a separator is run as
// given, relative to this process's working directory. Arguments reach the child verbatim,
// without a shell, so nothing needs quoting. Children inherit the environment, and the working
// directory unless the spec names one.

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"

namespace dsb {

/// A command to run.
struct ProcessSpec {
  /// The executable: a path, or a name looked up on PATH.
  std::string program;
  /// The arguments after the program's own name.
  std::vector<std::string> args{};
  /// Where the child runs; empty: this process's working directory. It must exist.
  std::filesystem::path working_dir{};
};

/// How a finished process ended.
struct ProcessResult {
  /// The exit code; negative when a signal ended the process (-9 for SIGKILL), as with Python's
  /// subprocess. A process killed at its timeout has the code of that kill.
  int exit_code = 0;
  std::string out{};  ///< Everything it wrote to stdout.
  std::string err{};  ///< Everything it wrote to stderr.
  bool timed_out = false;
};

/// Runs `spec` to completion with `input` on its stdin, which is then closed. A process still
/// running after `timeout` is killed, on POSIX with what it started in its process group (see
/// ChildProcess::Kill), and reported with timed_out set. Fails with kNotFound when
/// the program cannot be found or executed or the working directory does not exist, kIo when
/// the pipes cannot be made, kUnsupported on the web.
[[nodiscard]] Expected<ProcessResult> RunProcess(
    const ProcessSpec& spec, std::string_view input = {},
    std::chrono::milliseconds timeout = std::chrono::minutes(10));

/// Starts `spec` detached from this process: its own session (POSIX) or process group without a
/// console (Windows), stdio on the null device, never waited for, and still running when this
/// process exits. Returns its process id. Fails as RunProcess does.
[[nodiscard]] Expected<int> SpawnDetached(const ProcessSpec& spec);

/// The running program's own executable, to start it again: /proc/self/exe on Linux,
/// _NSGetExecutablePath on macOS, GetModuleFileNameW on Windows. Fails with kUnsupported on
/// other systems and on the web, kIo when the system cannot tell.
[[nodiscard]] Expected<std::filesystem::path> CurrentExecutable();

/// One line read from a child, or why there was none.
struct LineRead {
  enum class Status {
    kLine,     ///< `line` holds the next line, without its "\n" or "\r\n".
    kTimeout,  ///< No complete line arrived in time; ask again.
    kClosed,   ///< The child closed stdout and every line was read.
  };
  Status status = Status::kClosed;
  std::string line{};
};

/// Receives a child's stderr line by line, on a background thread: each line without its "\n"
/// or "\r\n", and an unterminated last line when stderr closes.
using ErrorLineSink = std::function<void(std::string_view line)>;

/// A running child with piped stdin, stdout and stderr, for line protocols such as MCP over
/// stdio. Background threads drain both output pipes, so a child never blocks on a full pipe:
/// stdout is split into lines for ReadLine, stderr is kept as a bounded tail and, on request,
/// passed on line by line.
///
/// WriteLine and CloseInput may be called from one thread while ReadLine is called from
/// another. Destroying a running child kills it and waits for it.
class ChildProcess {
 public:
  /// The most stderr kept, in bytes; older output is dropped.
  static constexpr std::size_t kErrorTailBytes = std::size_t{64} * 1024;

  /// Starts `spec`; `on_error_line`, when given, also receives each line of stderr, e.g. to
  /// relay a worker's log. Fails as RunProcess does.
  [[nodiscard]] static Expected<ChildProcess> Spawn(const ProcessSpec& spec,
                                                    ErrorLineSink on_error_line = {});

  ChildProcess(ChildProcess&&) noexcept;
  ChildProcess& operator=(ChildProcess&&) noexcept;
  ChildProcess(const ChildProcess&) = delete;
  ChildProcess& operator=(const ChildProcess&) = delete;
  ~ChildProcess();

  /// The child's process id.
  [[nodiscard]] int Id() const noexcept;

  /// Writes `line` and a "\n" to the child's stdin. Fails with kIo once the child stopped
  /// reading, e.g. because it exited, or after CloseInput.
  [[nodiscard]] Expected<void> WriteLine(std::string_view line);

  /// Closes the child's stdin, which tells a line server to finish. Idempotent.
  void CloseInput() noexcept;

  /// The next line of stdout, waiting at most `timeout` for it.
  [[nodiscard]] LineRead ReadLine(std::chrono::milliseconds timeout);

  /// The last kErrorTailBytes of stderr so far.
  [[nodiscard]] std::string ErrorTail() const;

  /// Whether the child is still running.
  [[nodiscard]] bool IsAlive();

  /// Waits for the child to exit, at most `timeout`; its exit code (see ProcessResult), or
  /// nullopt if it is still running. Once it returns a code, stderr has been read to its end:
  /// ErrorTail and the error sink have all of it (unless a grandchild holds stderr open, which
  /// is waited for at most a second).
  [[nodiscard]] std::optional<int> Wait(std::chrono::milliseconds timeout);

  /// Kills the child (SIGKILL, TerminateProcess) and waits for it and its stderr as Wait does;
  /// its exit code. Returns the code at once if it had already exited. On POSIX the child runs
  /// in a process group of its own, which the kill ends too: what the child started, unless it
  /// left the group.
  int Kill() noexcept;

 private:
  struct State;
  explicit ChildProcess(std::unique_ptr<State> state) noexcept;

  std::unique_ptr<State> state_;
};

}  // namespace dsb
