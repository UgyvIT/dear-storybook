// ChildProcess: a running child spoken to line by line, with the bookkeeping that keeps a reaped
// process from being killed.

#include "dsb/base/process.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

#include "process_native.h"
#include "process_pump.h"

namespace dsb {
namespace {

using process_native::Stream;
using process_pump::kDrainGrace;
using process_pump::kKillWait;
using process_pump::PollUntil;
using process_pump::Pump;

void StripCarriageReturn(std::string& line) {
  if (!line.empty() && line.back() == '\r') {
    line.pop_back();
  }
}

}  // namespace

struct ChildProcess::State {
  explicit State(std::unique_ptr<process_native::Child> child) : native(std::move(child)) {}
  State(const State&) = delete;
  State& operator=(const State&) = delete;
  State(State&&) = delete;
  State& operator=(State&&) = delete;
  ~State() { Kill(); }

  void AddOutput(std::string_view bytes) {
    {
      const std::scoped_lock lock(lines_mutex);
      // Only the new bytes can end a line: a line many reads long (a tool result with images)
      // is not searched again for each read, nor the rest moved for each line taken.
      const std::size_t searched = partial.size();
      partial += bytes;
      std::size_t start = 0;
      for (std::size_t end = partial.find('\n', searched); end != std::string::npos;
           end = partial.find('\n', start)) {
        std::string line = partial.substr(start, end - start);
        start = end + 1;
        StripCarriageReturn(line);
        lines.push_back(std::move(line));
      }
      partial.erase(0, start);
    }
    line_ready.notify_all();
  }

  void CloseOutput() {
    {
      const std::scoped_lock lock(lines_mutex);
      if (!partial.empty()) {
        StripCarriageReturn(partial);
        lines.push_back(std::exchange(partial, {}));
      }
      output_closed = true;
    }
    line_ready.notify_all();
  }

  void AddError(std::string_view bytes) {
    {
      const std::scoped_lock lock(error_mutex);
      error_tail += bytes;
      if (error_tail.size() > kErrorTailBytes) {
        error_tail.erase(0, error_tail.size() - kErrorTailBytes);
      }
    }
    if (!error_sink) {
      return;
    }
    error_partial += bytes;  // only the stderr pump touches it
    std::size_t start = 0;
    for (std::size_t end = 0; (end = error_partial.find('\n', start)) != std::string::npos;
         start = end + 1) {
      std::string line = error_partial.substr(start, end - start);
      StripCarriageReturn(line);
      error_sink(line);
    }
    error_partial.erase(0, start);
  }

  void CloseError() {
    if (error_sink && !error_partial.empty()) {
      StripCarriageReturn(error_partial);
      error_sink(std::exchange(error_partial, {}));
    }
    {
      const std::scoped_lock lock(error_mutex);
      error_closed = true;
    }
    error_ended.notify_all();
  }

  // Waits, at most `timeout`, until stderr has been read to its end.
  void AwaitErrorEnd(std::chrono::milliseconds timeout) {
    std::unique_lock lock(error_mutex);
    error_ended.wait_for(lock, timeout, [this] { return error_closed; });
  }

  // The exit code once the child has exited; reaps it at most once.
  std::optional<int> Poll() noexcept {
    const std::scoped_lock lock(exit_mutex);
    if (!exit_code) {
      exit_code = native->TryWait();
    }
    return exit_code;
  }

  int Kill() noexcept {
    {
      const std::scoped_lock lock(exit_mutex);
      if (!exit_code) {
        exit_code = native->TryWait();
      }
      if (exit_code) {
        return *exit_code;
      }
      native->Kill();  // under the lock, so never after another thread reaped the child
    }
    return PollUntil([this] { return Poll(); }, kKillWait).value_or(-1);
  }

  std::unique_ptr<process_native::Child> native;

  std::mutex lines_mutex;
  std::condition_variable line_ready;
  std::deque<std::string> lines;
  std::string partial;
  bool output_closed = false;

  mutable std::mutex error_mutex;
  std::string error_tail;
  std::condition_variable error_ended;
  bool error_closed = false;
  ErrorLineSink error_sink;
  std::string error_partial;

  std::mutex input_mutex;

  std::mutex exit_mutex;
  std::optional<int> exit_code;

  // Last, so that they stop and join before the members they use are destroyed.
  std::jthread output_pump;
  std::jthread error_pump;
};

Expected<ChildProcess> ChildProcess::Spawn(const ProcessSpec& spec, ErrorLineSink on_error_line) {
  Expected<std::unique_ptr<process_native::Child>> spawned = process_native::StartPiped(spec);
  if (!spawned) {
    return Unexpected(std::move(spawned).error());
  }
  auto state = std::make_unique<State>(std::move(spawned).value());
  state->error_sink = std::move(on_error_line);
  State* const shared = state.get();
  state->output_pump = Pump(
      *shared->native, Stream::kOut, [shared](std::string_view bytes) { shared->AddOutput(bytes); },
      [shared] { shared->CloseOutput(); });
  state->error_pump = Pump(
      *shared->native, Stream::kErr, [shared](std::string_view bytes) { shared->AddError(bytes); },
      [shared] { shared->CloseError(); });
  return ChildProcess(std::move(state));
}

ChildProcess::ChildProcess(std::unique_ptr<State> state) noexcept : state_(std::move(state)) {}
ChildProcess::ChildProcess(ChildProcess&&) noexcept = default;
ChildProcess& ChildProcess::operator=(ChildProcess&&) noexcept = default;
ChildProcess::~ChildProcess() = default;

int ChildProcess::Id() const noexcept {
  return state_->native->Id();
}

Expected<void> ChildProcess::WriteLine(std::string_view line) {
  std::string bytes;
  bytes.reserve(line.size() + 1);
  bytes += line;
  bytes += '\n';
  const std::scoped_lock lock(state_->input_mutex);
  return state_->native->Write(bytes);
}

void ChildProcess::CloseInput() noexcept {
  const std::scoped_lock lock(state_->input_mutex);
  state_->native->CloseInput();
}

LineRead ChildProcess::ReadLine(std::chrono::milliseconds timeout) {
  std::unique_lock lock(state_->lines_mutex);
  state_->line_ready.wait_for(lock, timeout,
                              [this] { return !state_->lines.empty() || state_->output_closed; });
  if (!state_->lines.empty()) {
    LineRead read{.status = LineRead::Status::kLine, .line = std::move(state_->lines.front())};
    state_->lines.pop_front();
    return read;
  }
  return LineRead{
      .status = state_->output_closed ? LineRead::Status::kClosed : LineRead::Status::kTimeout,
      .line = {}};
}

std::string ChildProcess::ErrorTail() const {
  const std::scoped_lock lock(state_->error_mutex);
  return state_->error_tail;
}

bool ChildProcess::IsAlive() {
  return !state_->Poll().has_value();
}

std::optional<int> ChildProcess::Wait(std::chrono::milliseconds timeout) {
  const std::optional<int> code = PollUntil([this] { return state_->Poll(); }, timeout);
  if (code) {
    state_->AwaitErrorEnd(kDrainGrace);
  }
  return code;
}

int ChildProcess::Kill() noexcept {
  const int code = state_->Kill();
  state_->AwaitErrorEnd(kDrainGrace);
  return code;
}

}  // namespace dsb
