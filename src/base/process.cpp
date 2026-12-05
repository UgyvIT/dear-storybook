// The platform-independent half of child processes: output pumps, line splitting, timeouts and
// the bookkeeping that keeps a reaped process from being killed.

#include "dsb/base/process.h"

#include <algorithm>
#include <array>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <stop_token>
#include <thread>
#include <utility>

#include "process_native.h"

namespace dsb {
namespace {

using namespace std::chrono_literals;
using process_native::Stream;

// How often a pump looks for a stop request while its stream is quiet.
constexpr auto kPumpPoll = 50ms;
// How long output may stay open after the process exited, e.g. held by a grandchild such as a
// compiler server, before the pumps give up on it.
constexpr auto kDrainGrace = 1s;
// How long a killed process gets to be reaped.
constexpr auto kKillWait = 10s;
constexpr std::size_t kChunkBytes = std::size_t{64} * 1024;

// Reads `stream` on a thread until it closes, fails or is asked to stop, handing each chunk to
// `sink`; calls `close` at the end.
template <typename Sink, typename Close>
std::jthread Pump(process_native::Child& child, Stream stream, Sink sink, Close close) {
  return std::jthread([&child, stream, sink = std::move(sink),
                       close = std::move(close)](const std::stop_token& stop) mutable {
    std::array<char, kChunkBytes> buffer{};
    while (!stop.stop_requested()) {
      const Expected<process_native::ReadChunk> chunk = child.Read(stream, buffer, kPumpPoll);
      if (!chunk || chunk->closed) {
        break;
      }
      if (chunk->size > 0) {
        sink(std::string_view(buffer.data(), chunk->size));
      }
    }
    close();
  });
}

// Calls `poll` until it returns an exit code or `timeout` passes, backing off up to 20 ms.
template <typename Poll>
std::optional<int> PollUntil(Poll poll, std::chrono::milliseconds timeout) {
  const auto deadline = std::chrono::steady_clock::now() + timeout;
  std::chrono::milliseconds pause = 1ms;
  while (true) {
    if (const std::optional<int> code = poll()) {
      return code;
    }
    const auto now = std::chrono::steady_clock::now();
    if (now >= deadline) {
      return std::nullopt;
    }
    std::this_thread::sleep_for(
        std::min<std::chrono::steady_clock::duration>(pause, deadline - now));
    pause = std::min(pause * 2, std::chrono::milliseconds(20));
  }
}

void StripCarriageReturn(std::string& line) {
  if (!line.empty() && line.back() == '\r') {
    line.pop_back();
  }
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// RunProcess, SpawnDetached

Expected<ProcessResult> RunProcess(const ProcessSpec& spec, std::string_view input,
                                   std::chrono::milliseconds timeout) {
  Expected<std::unique_ptr<process_native::Child>> spawned = process_native::SpawnPiped(spec);
  if (!spawned) {
    return Unexpected(std::move(spawned).error());
  }
  process_native::Child& child = **spawned;
  ProcessResult result;
  std::mutex mutex;
  std::condition_variable streams_closed;
  int open_streams = 2;
  const auto on_close = [&] {
    {
      const std::scoped_lock lock(mutex);
      --open_streams;
    }
    streams_closed.notify_all();
  };
  {
    // Each pump alone appends to its string until it is joined at the end of this scope.
    const std::jthread out =
        Pump(child, Stream::kOut, [&](std::string_view bytes) { result.out += bytes; }, on_close);
    const std::jthread err =
        Pump(child, Stream::kErr, [&](std::string_view bytes) { result.err += bytes; }, on_close);
    // Input is written on its own thread, so that a child that never reads it still meets its
    // timeout; the write fails once the child is gone.
    std::jthread writer;
    if (input.empty()) {
      child.CloseInput();
    } else {
      writer = std::jthread([&child, input] {
        static_cast<void>(child.Write(input));
        child.CloseInput();
      });
    }
    std::optional<int> code = PollUntil([&] { return child.TryWait(); }, timeout);
    if (!code) {
      child.Kill();
      result.timed_out = true;
      code = PollUntil([&] { return child.TryWait(); }, kKillWait);
    }
    result.exit_code = code.value_or(-1);
    std::unique_lock lock(mutex);
    streams_closed.wait_for(lock, kDrainGrace, [&] { return open_streams == 0; });
  }
  return result;
}

Expected<int> SpawnDetached(const ProcessSpec& spec) {
  return process_native::SpawnDetached(spec);
}

// ---------------------------------------------------------------------------------------------
// ChildProcess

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
      partial += bytes;
      std::size_t end = 0;
      while ((end = partial.find('\n')) != std::string::npos) {
        std::string line = partial.substr(0, end);
        partial.erase(0, end + 1);
        StripCarriageReturn(line);
        lines.push_back(std::move(line));
      }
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
    const std::scoped_lock lock(error_mutex);
    error_tail += bytes;
    if (error_tail.size() > kErrorTailBytes) {
      error_tail.erase(0, error_tail.size() - kErrorTailBytes);
    }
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

  std::mutex input_mutex;

  std::mutex exit_mutex;
  std::optional<int> exit_code;

  // Last, so that they stop and join before the members they use are destroyed.
  std::jthread output_pump;
  std::jthread error_pump;
};

Expected<ChildProcess> ChildProcess::Spawn(const ProcessSpec& spec) {
  Expected<std::unique_ptr<process_native::Child>> spawned = process_native::SpawnPiped(spec);
  if (!spawned) {
    return Unexpected(std::move(spawned).error());
  }
  auto state = std::make_unique<State>(std::move(spawned).value());
  State* const shared = state.get();
  state->output_pump = Pump(
      *shared->native, Stream::kOut, [shared](std::string_view bytes) { shared->AddOutput(bytes); },
      [shared] { shared->CloseOutput(); });
  state->error_pump = Pump(
      *shared->native, Stream::kErr, [shared](std::string_view bytes) { shared->AddError(bytes); },
      [] {});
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
  return PollUntil([this] { return state_->Poll(); }, timeout);
}

int ChildProcess::Kill() noexcept {
  return state_->Kill();
}

}  // namespace dsb
