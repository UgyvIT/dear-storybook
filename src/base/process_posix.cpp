// Child processes on POSIX: posix_spawn with pipes, poll for timed reads, waitpid for exit.

#include <array>
#include <cerrno>
#include <csignal>
#include <cstdint>
#include <filesystem>
#include <format>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include <fcntl.h>
#include <poll.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

#include "posix_pipe.h"
#include "process_native.h"

extern char**
    environ;  // NOLINT(readability-redundant-declaration): not declared by unistd.h on macOS

namespace dsb::process_native {
namespace {

using posix::Fd;
using posix::IoError;
using posix::MakePipe;
using posix::Pipe;

// The argv of `spec`: the program, its arguments and a null. Points into `spec`.
std::vector<char*> Argv(const ProcessSpec& spec) {
  std::vector<char*> argv;
  argv.reserve(spec.args.size() + 2);
  // posix_spawn takes char* const[] for historical reasons and never writes through it.
  argv.push_back(
      const_cast<char*>(spec.program.c_str()));  // NOLINT(cppcoreguidelines-pro-type-const-cast)
  for (const std::string& arg : spec.args) {
    argv.push_back(
        const_cast<char*>(arg.c_str()));  // NOLINT(cppcoreguidelines-pro-type-const-cast)
  }
  argv.push_back(nullptr);
  return argv;
}

// posix_spawn attributes and file actions, destroyed on scope exit.
class SpawnSetup {
 public:
  SpawnSetup() {
    ::posix_spawnattr_init(&attributes_);
    ::posix_spawn_file_actions_init(&actions_);
  }
  SpawnSetup(const SpawnSetup&) = delete;
  SpawnSetup& operator=(const SpawnSetup&) = delete;
  SpawnSetup(SpawnSetup&&) = delete;
  SpawnSetup& operator=(SpawnSetup&&) = delete;
  ~SpawnSetup() {
    ::posix_spawn_file_actions_destroy(&actions_);
    ::posix_spawnattr_destroy(&attributes_);
  }

  // The child starts with no blocked signals and SIGPIPE at its default, whatever this
  // thread has; `flags` adds more.
  void SetFlags(short flags) {
    sigset_t none;
    sigemptyset(&none);
    ::posix_spawnattr_setsigmask(&attributes_, &none);
    sigset_t defaults;
    sigemptyset(&defaults);
    sigaddset(&defaults, SIGPIPE);
    ::posix_spawnattr_setsigdefault(&attributes_, &defaults);
    // NOLINTNEXTLINE(hicpp-signed-bitwise): the POSIX flags are plain ints
    ::posix_spawnattr_setflags(
        &attributes_, static_cast<short>(POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF | flags));
  }

  void Dup(int fd, int target) { ::posix_spawn_file_actions_adddup2(&actions_, fd, target); }

  // Runs the child in `directory`; empty keeps ours.
  [[nodiscard]] Expected<void> ChangeDirectory(const std::filesystem::path& directory) {
    if (directory.empty()) {
      return {};
    }
    // posix_spawn_file_actions_addchdir_np: glibc 2.29 and macOS 10.15 have it.
#if defined(__APPLE__) \
    || (defined(__GLIBC__) && (__GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 29)))
    ::posix_spawn_file_actions_addchdir_np(&actions_, directory.c_str());
    return {};
#else
    return Unexpected(Error{.code = ErrorCode::kUnsupported,
                            .message = "This system cannot start a program in another directory"});
#endif
  }
  void OpenNull(int target, int mode) {
    ::posix_spawn_file_actions_addopen(&actions_, target, "/dev/null", mode, 0);
  }

  // Starts `spec`; its pid. A program without '/' is looked up on PATH.
  Expected<pid_t> Spawn(const ProcessSpec& spec) {
    std::vector<char*> argv = Argv(spec);
    pid_t pid = -1;
    const bool search = spec.program.find('/') == std::string::npos;
    const int result = search ? ::posix_spawnp(&pid, spec.program.c_str(), &actions_, &attributes_,
                                               argv.data(), environ)
                              : ::posix_spawn(&pid, spec.program.c_str(), &actions_, &attributes_,
                                              argv.data(), environ);
    if (result != 0) {
      return Unexpected(Error{.code = (result == ENOENT || result == EACCES || result == ENOEXEC)
                                          ? ErrorCode::kNotFound
                                          : ErrorCode::kIo,
                              .message = std::format("Cannot run '{}': {}", spec.program,
                                                     std::generic_category().message(result)),
                              .context = spec.program});
    }
    return pid;
  }

 private:
  posix_spawnattr_t attributes_{};
  posix_spawn_file_actions_t actions_{};
};

int ExitCode(int status) noexcept {
  if (WIFEXITED(status)) {
    return WEXITSTATUS(status);
  }
  if (WIFSIGNALED(status)) {
    return -WTERMSIG(status);
  }
  return -1;
}

class PosixChild final : public Child {
 public:
  PosixChild(pid_t pid, Fd input, Fd output, Fd error) noexcept
      : pid_(pid), input_(std::move(input)), output_(std::move(output)), error_(std::move(error)) {}

  [[nodiscard]] int Id() const noexcept override { return static_cast<int>(pid_); }

  [[nodiscard]] Expected<ReadChunk> Read(Stream stream, std::span<char> buffer,
                                         std::chrono::milliseconds timeout) override {
    const int fd = stream == Stream::kOut ? output_.Get() : error_.Get();
    pollfd request{.fd = fd, .events = POLLIN, .revents = 0};
    const int ready = ::poll(&request, 1, static_cast<int>(timeout.count()));
    if (ready < 0) {
      return errno == EINTR ? Expected<ReadChunk>(ReadChunk{})
                            : Unexpected(IoError("Cannot wait for the child's output", errno));
    }
    if (ready == 0) {
      return ReadChunk{};
    }
    const ssize_t size = ::read(fd, buffer.data(), buffer.size());
    if (size < 0) {
      return errno == EINTR || errno == EAGAIN
                 ? Expected<ReadChunk>(ReadChunk{})
                 : Unexpected(IoError("Cannot read the child's output", errno));
    }
    return ReadChunk{.size = static_cast<std::size_t>(size), .closed = size == 0};
  }

  [[nodiscard]] Expected<void> Write(std::string_view bytes) override {
    if (!input_.Valid()) {
      return Unexpected(Error{.code = ErrorCode::kIo, .message = "The child's input is closed"});
    }
    return posix::WriteAll(input_.Get(), bytes);
  }

  void CloseInput() noexcept override { input_.Reset(); }

  [[nodiscard]] std::optional<int> TryWait() noexcept override {
    int status = 0;
    pid_t result = 0;
    do {
      result = ::waitpid(pid_, &status, WNOHANG);
    } while (result < 0 && errno == EINTR);
    if (result == pid_) {
      return ExitCode(status);
    }
    if (result < 0) {
      return -1;  // not our child any more: nothing left to wait for
    }
    return std::nullopt;
  }

  // The child's process group too: what it started, such as a build tool's compilers, unless
  // they left it. The group is the child's own, and its id cannot be taken while the child is
  // not reaped, which Kill never follows.
  void Kill() noexcept override {
    ::kill(-pid_, SIGKILL);
    ::kill(pid_, SIGKILL);  // in case it left the group itself
  }

 private:
  pid_t pid_;
  Fd input_;
  Fd output_;
  Fd error_;
};

}  // namespace

Expected<std::unique_ptr<Child>> SpawnPiped(const ProcessSpec& spec) {
  Expected<Pipe> input = MakePipe();
  Expected<Pipe> output = MakePipe();
  Expected<Pipe> error = MakePipe();
  for (const Expected<Pipe>* pipe : {&input, &output, &error}) {
    if (!*pipe) {
      return Unexpected(pipe->error());
    }
  }
#ifdef F_SETNOSIGPIPE
  ::fcntl(input->write.Get(), F_SETNOSIGPIPE, 1);
#endif
  SpawnSetup setup;
  // A process group of its own, which Kill ends with it; the terminal's Ctrl+C reaches it only
  // through this process, whose end closes its pipes.
  short flags = POSIX_SPAWN_SETPGROUP;
#ifdef POSIX_SPAWN_CLOEXEC_DEFAULT
  // Closes the pipes of children spawned meanwhile, too.
  // NOLINTNEXTLINE(hicpp-signed-bitwise): the POSIX flags are plain ints
  flags = static_cast<short>(flags | POSIX_SPAWN_CLOEXEC_DEFAULT);
#endif
  setup.SetFlags(flags);
  if (Expected<void> moved = setup.ChangeDirectory(spec.working_dir); !moved) {
    return Unexpected(std::move(moved).error());
  }
  setup.Dup(input->read.Get(), STDIN_FILENO);
  setup.Dup(output->write.Get(), STDOUT_FILENO);
  setup.Dup(error->write.Get(), STDERR_FILENO);
  Expected<pid_t> pid = setup.Spawn(spec);
  if (!pid) {
    return Unexpected(std::move(pid).error());
  }
  return std::make_unique<PosixChild>(*pid, std::move(input->write), std::move(output->read),
                                      std::move(error->read));
}

Expected<int> SpawnDetached(const ProcessSpec& spec) {
  SpawnSetup setup;
#ifdef POSIX_SPAWN_SETSID
  setup.SetFlags(POSIX_SPAWN_SETSID);
#else
  setup.SetFlags(POSIX_SPAWN_SETPGROUP);  // a group of its own: no Ctrl+C from our terminal
#endif
  if (Expected<void> moved = setup.ChangeDirectory(spec.working_dir); !moved) {
    return Unexpected(std::move(moved).error());
  }
  setup.OpenNull(STDIN_FILENO, O_RDONLY);
  setup.OpenNull(STDOUT_FILENO, O_WRONLY);
  setup.OpenNull(STDERR_FILENO, O_WRONLY);
  Expected<pid_t> pid = setup.Spawn(spec);
  if (!pid) {
    return Unexpected(std::move(pid).error());
  }
  // Reap it whenever it exits, so that it never lingers as a zombie of a long-lived server.
  std::thread([child = *pid] {
    int status = 0;
    while (::waitpid(child, &status, 0) < 0 && errno == EINTR) {
    }
  }).detach();
  return static_cast<int>(*pid);
}

}  // namespace dsb::process_native

namespace dsb {

Expected<std::filesystem::path> CurrentExecutable() {
#ifdef __linux__
  std::error_code error;
  std::filesystem::path path = std::filesystem::read_symlink("/proc/self/exe", error);
  if (error) {
    return Unexpected(posix::IoError("Cannot read /proc/self/exe", error.value()));
  }
  return path;
#elif defined(__APPLE__)
  std::uint32_t size = 0;
  _NSGetExecutablePath(nullptr, &size);
  std::string buffer(size, '\0');
  if (_NSGetExecutablePath(buffer.data(), &size) != 0) {
    return Unexpected(Error{.code = ErrorCode::kIo, .message = "Cannot find this program's path"});
  }
  buffer.resize(std::char_traits<char>::length(buffer.c_str()));
  std::error_code error;
  std::filesystem::path path = std::filesystem::weakly_canonical(buffer, error);
  return error ? std::filesystem::path(buffer) : path;
#else
  return Unexpected(Error{.code = ErrorCode::kUnsupported,
                          .message = "This system cannot tell a program its own path"});
#endif
}

}  // namespace dsb
