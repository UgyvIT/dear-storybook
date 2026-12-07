// This program's own path on POSIX systems: /proc/self/exe on Linux, the loader's record on
// macOS.

#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

#include "dsb/base/expected.h"
#include "dsb/base/process.h"

#include "posix_pipe.h"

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
