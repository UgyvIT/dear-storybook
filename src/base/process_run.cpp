// RunProcess and SpawnDetached: a child run to completion, and one left to run on its own.

#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <string_view>
#include <thread>
#include <utility>

#include "dsb/base/process.h"

#include "process_native.h"
#include "process_pump.h"

namespace dsb {

using process_native::Stream;
using process_pump::kDrainGrace;
using process_pump::kKillWait;
using process_pump::PollUntil;
using process_pump::Pump;

Expected<ProcessResult> RunProcess(const ProcessSpec& spec, std::string_view input,
                                   std::chrono::milliseconds timeout) {
  const Expected<ProcessSpec> prepared = process_native::Prepare(spec);
  if (!prepared) {
    return Unexpected(prepared.error());
  }
  Expected<std::unique_ptr<process_native::Child>> spawned = process_native::SpawnPiped(*prepared);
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
  const Expected<ProcessSpec> prepared = process_native::Prepare(spec);
  if (!prepared) {
    return Unexpected(prepared.error());
  }
  return process_native::SpawnDetached(*prepared);
}

}  // namespace dsb
