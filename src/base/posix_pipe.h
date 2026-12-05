#pragma once

// File descriptors and pipes for the POSIX child processes.

#include <string_view>
#include <utility>

#include <unistd.h>

#include "dsb/base/expected.h"

namespace dsb::posix {

/// kIo with `what` and the system's words for `error_number`.
[[nodiscard]] Error IoError(std::string_view what, int error_number);

/// A file descriptor, closed on destruction.
class Fd {
 public:
  Fd() = default;
  explicit Fd(int fd) noexcept : fd_(fd) {}
  Fd(const Fd&) = delete;
  Fd& operator=(const Fd&) = delete;
  Fd(Fd&& other) noexcept : fd_(other.Release()) {}
  Fd& operator=(Fd&& other) noexcept {
    Reset(other.Release());
    return *this;
  }
  ~Fd() { Reset(); }

  [[nodiscard]] int Get() const noexcept { return fd_; }
  [[nodiscard]] bool Valid() const noexcept { return fd_ >= 0; }
  int Release() noexcept { return std::exchange(fd_, -1); }
  void Reset(int fd = -1) noexcept {
    if (fd_ >= 0) {
      ::close(fd_);
    }
    fd_ = fd;
  }

 private:
  int fd_ = -1;
};

struct Pipe {
  Fd read;
  Fd write;
};

/// A pipe whose ends are closed on exec, so that only the dup2'd copies reach a child.
[[nodiscard]] Expected<Pipe> MakePipe();

/// Writes all of `bytes` to `fd`, retrying after signals. A pipe nobody reads fails with kIo
/// instead of raising SIGPIPE (on macOS the descriptor must have F_SETNOSIGPIPE).
[[nodiscard]] Expected<void> WriteAll(int fd, std::string_view bytes);

}  // namespace dsb::posix
