#pragma once

// What each platform implements for dsb/base/process.h: spawning, and the raw operations on a
// piped child. process.cpp builds the threads, line splitting and timeouts on top.

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/base/process.h"

namespace dsb::process_native {

enum class Stream { kOut, kErr };

/// What one read got: `size` bytes, or none and `closed` at the end of the stream. Neither
/// means the timeout passed with nothing to read.
struct ReadChunk {
  std::size_t size = 0;
  bool closed = false;
};

/// A spawned child with piped stdin, stdout and stderr. Read is called for each stream from
/// its own thread; Write and CloseInput from one other thread; TryWait and Kill are serialized
/// by the caller, and Kill is never called once TryWait reported an exit code.
class Child {
 public:
  Child() = default;
  Child(const Child&) = delete;
  Child& operator=(const Child&) = delete;
  Child(Child&&) = delete;
  Child& operator=(Child&&) = delete;
  virtual ~Child() = default;

  [[nodiscard]] virtual int Id() const noexcept = 0;

  /// Reads what `stream` has, waiting at most `timeout` for something. Fails with kIo.
  [[nodiscard]] virtual Expected<ReadChunk> Read(Stream stream, std::span<char> buffer,
                                                 std::chrono::milliseconds timeout) = 0;

  /// Writes all of `bytes` to stdin. Fails with kIo, never with a signal, once nobody reads.
  [[nodiscard]] virtual Expected<void> Write(std::string_view bytes) = 0;

  /// Closes stdin. Idempotent.
  virtual void CloseInput() noexcept = 0;

  /// The exit code if the child has exited (reaping it), nullopt while it runs.
  [[nodiscard]] virtual std::optional<int> TryWait() noexcept = 0;

  /// Kills the child without waiting for it; on POSIX, what it started in its process group too.
  virtual void Kill() noexcept = 0;
};

/// `spec` ready for a platform's spawn: a relative program path with a separator made absolute
/// against this process's working directory (so that a working_dir does not change what runs),
/// and the working directory checked. Fails with kNotFound for a missing working directory.
[[nodiscard]] Expected<ProcessSpec> Prepare(const ProcessSpec& spec);

/// Starts `spec`, which Prepare returned, with piped stdio.
[[nodiscard]] Expected<std::unique_ptr<Child>> SpawnPiped(const ProcessSpec& spec);

/// Prepares `spec` and starts it with piped stdio: what every piped child goes through.
[[nodiscard]] Expected<std::unique_ptr<Child>> StartPiped(const ProcessSpec& spec);

/// Starts `spec`, which Prepare returned, detached; its process id.
[[nodiscard]] Expected<int> SpawnDetached(const ProcessSpec& spec);

}  // namespace dsb::process_native
