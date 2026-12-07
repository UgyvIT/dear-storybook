#include "posix_pipe.h"

#include <array>
#include <cerrno>
#include <csignal>
#include <cstddef>
#include <format>
#include <string_view>
#include <system_error>

#include <fcntl.h>

namespace dsb::posix {
namespace {

// Writes to a pipe whose reader may be gone, failing with EPIPE instead of raising SIGPIPE.
ssize_t WriteWithoutSigpipe(int fd, const char* data, std::size_t size) {
#ifdef F_SETNOSIGPIPE
  return ::write(fd, data, size);
#else
  // Block SIGPIPE for this thread, and consume the one the write raised unless one was already
  // pending, so that the process neither dies nor sees a signal it did not cause. A write that
  // waited for room when the reader went away raises it too, yet returns the bytes it wrote:
  // the signal is looked for whatever the write returned.
  sigset_t pipe_signal;
  sigemptyset(&pipe_signal);
  sigaddset(&pipe_signal, SIGPIPE);
  sigset_t pending;
  sigpending(&pending);
  const bool was_pending = sigismember(&pending, SIGPIPE) == 1;
  sigset_t previous;
  ::pthread_sigmask(SIG_BLOCK, &pipe_signal, &previous);
  const ssize_t written = ::write(fd, data, size);
  const int saved = errno;
  if (!was_pending) {
    const timespec no_wait{};
    while (::sigtimedwait(&pipe_signal, nullptr, &no_wait) < 0 && errno == EINTR) {
    }
  }
  errno = saved;
  ::pthread_sigmask(SIG_SETMASK, &previous, nullptr);
  return written;
#endif
}

}  // namespace

Error IoError(std::string_view what, int error_number) {
  return Error{
      .code = ErrorCode::kIo,
      .message = std::format("{}: {}", what, std::generic_category().message(error_number))};
}

Expected<Pipe> MakePipe() {
  std::array<int, 2> fds{};
#ifdef __linux__
  if (::pipe2(fds.data(), O_CLOEXEC) != 0) {
    return Unexpected(IoError("Cannot create a pipe", errno));
  }
#else
  if (::pipe(fds.data()) != 0) {
    return Unexpected(IoError("Cannot create a pipe", errno));
  }
  ::fcntl(fds[0], F_SETFD, FD_CLOEXEC);
  ::fcntl(fds[1], F_SETFD, FD_CLOEXEC);
#endif
  return Pipe{.read = Fd(fds[0]), .write = Fd(fds[1])};
}

Expected<void> WriteAll(int fd, std::string_view bytes) {
  while (!bytes.empty()) {
    const ssize_t written = WriteWithoutSigpipe(fd, bytes.data(), bytes.size());
    if (written < 0) {
      if (errno == EINTR) {
        continue;
      }
      return Unexpected(IoError("Cannot write to the child", errno));
    }
    bytes.remove_prefix(static_cast<std::size_t>(written));
  }
  return {};
}

}  // namespace dsb::posix
