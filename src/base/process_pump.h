#pragma once

// What RunProcess and ChildProcess share: the threads that drain a child's output and the poll
// that waits for its exit.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <optional>
#include <stop_token>
#include <string_view>
#include <thread>
#include <utility>

#include "process_native.h"

namespace dsb::process_pump {

// How often a pump looks for a stop request while its stream is quiet.
inline constexpr auto kPumpPoll = std::chrono::milliseconds(50);
// How long output may stay open after the process exited, e.g. held by a grandchild such as a
// compiler server, before the pumps give up on it.
inline constexpr auto kDrainGrace = std::chrono::seconds(1);
// How long a killed process gets to be reaped.
inline constexpr auto kKillWait = std::chrono::seconds(10);
inline constexpr std::size_t kChunkBytes = std::size_t{64} * 1024;

// Reads `stream` on a thread until it closes, fails or is asked to stop, handing each chunk to
// `sink`; calls `close` at the end.
template <typename Sink, typename Close>
std::jthread Pump(process_native::Child& child, process_native::Stream stream, Sink sink,
                  Close close) {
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
  std::chrono::milliseconds pause(1);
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

}  // namespace dsb::process_pump
