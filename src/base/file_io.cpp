#include "dsb/base/file_io.h"

#include <atomic>
#include <cerrno>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#ifndef _WIN32
#include <unistd.h>
#endif

namespace dsb {
namespace {

std::string PathContext(const std::filesystem::path& path) {
  return path.generic_string();
}

Unexpected<Error> IoError(std::string_view action, const std::filesystem::path& path,
                          const std::error_code& error = {}) {
  std::string message = std::format("Cannot {} file", action);
  if (error) {
    message += ": " + error.message();
  }
  return MakeError(ErrorCode::kIo, std::move(message), PathContext(path));
}

// Why a file stream failed, as errno has it right after: the standard does not promise errno,
// but the C library every standard library's file streams go through sets it ("Permission
// denied", "No space left on device"). Empty when it says nothing.
std::error_code StreamFailure(int reason) {
  return reason != 0 ? std::error_code(reason, std::generic_category()) : std::error_code();
}

// A sibling name unique within this process and unlikely to collide across processes.
std::filesystem::path TemporarySibling(const std::filesystem::path& path) {
  static std::atomic<std::uint64_t> counter{0};
  static const std::uint64_t kProcessSalt = std::random_device{}();
  std::filesystem::path temporary = path;
  temporary += std::format(".tmp-{:x}-{}", kProcessSalt, counter.fetch_add(1));
  return temporary;
}

// The file a write to `path` changes: through a symbolic link, the one it leads to, as opening
// the link would write. Renaming over the link itself would cut it off from that file (a
// settings file kept in a dotfiles repository). A link that leads nowhere is replaced.
std::filesystem::path WriteTarget(const std::filesystem::path& path) {
  std::error_code error;
  if (!std::filesystem::is_symlink(path, error)) {
    return path;
  }
  std::filesystem::path target = std::filesystem::canonical(path, error);
  return error ? path : target;
}

// Gives `temporary` the permissions of the file at `target` it is to replace, if there is one:
// it was created with the defaults, which would widen a private file or narrow a shared one.
std::error_code KeepPermissions(const std::filesystem::path& target,
                                const std::filesystem::path& temporary) {
  std::error_code error;
  const std::filesystem::file_status replaced = std::filesystem::status(target, error);
  if (error || !std::filesystem::is_regular_file(replaced)) {
    return {};  // nothing there yet, or nothing a rename could replace
  }
  std::filesystem::permissions(temporary, replaced.permissions(),
                               std::filesystem::perm_options::replace, error);
  return error;
}

template <class Container>
Expected<Container> ReadFile(const std::filesystem::path& path) {
  std::error_code error;
  // A directory opens as a file on POSIX systems; reading it then fails (libstdc++) or finds
  // nothing (libc++).
  if (std::filesystem::is_directory(path, error)) {
    return IoError("read", path, std::make_error_code(std::errc::is_a_directory));
  }
  errno = 0;
  std::ifstream stream(path, std::ios::binary);
  if (!stream) {
    const std::error_code reason = StreamFailure(errno);
    // Missing only when the lookup says so: one that fails (a loop of links, a directory that
    // cannot be searched) does not tell.
    const bool exists = std::filesystem::exists(path, error);
    if (error) {
      return IoError("open", path, error);
    }
    if (!exists) {
      return MakeError(ErrorCode::kNotFound, "File does not exist", PathContext(path));
    }
    return IoError("open", path, reason);
  }
  try {
    errno = 0;
    Container data{std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
    if (stream.bad()) {
      return IoError("read", path, StreamFailure(errno));
    }
    return data;
  } catch (const std::ios_base::failure&) {
    // libstdc++ throws on a failed read, whatever the mask says
    return IoError("read", path, StreamFailure(errno));
  }
}

}  // namespace

Expected<std::vector<std::uint8_t>> ReadBinaryFile(const std::filesystem::path& path) {
  return ReadFile<std::vector<std::uint8_t>>(path);
}

Expected<std::string> ReadTextFile(const std::filesystem::path& path) {
  return ReadFile<std::string>(path);
}

Expected<void> EnsureDirectory(const std::filesystem::path& path) {
  std::error_code error;
  if (std::filesystem::is_directory(path, error)) {
    return {};
  }
  std::filesystem::create_directories(path, error);
  if (error) {
    return MakeError(ErrorCode::kIo, "Cannot create directory: " + error.message(),
                     PathContext(path));
  }
  return {};
}

bool IsWritable(const std::filesystem::path& path) {
#ifdef _WIN32
  std::error_code error;
  if (std::filesystem::is_directory(path, error)) {
    return true;
  }
  return std::filesystem::is_regular_file(path, error)
         && std::ofstream(path, std::ios::app | std::ios::binary).is_open();
#else
  return ::access(path.c_str(), W_OK) == 0;
#endif
}

Expected<void> WriteFileAtomic(const std::filesystem::path& path,
                               std::span<const std::uint8_t> bytes) {
  const std::filesystem::path target = WriteTarget(path);
  // A directory cannot become a file. Said as reading one says it: the rename over it would
  // fail later and less clearly, and through a path that ends in a separator, with "Not a
  // directory", after making the temporary file inside it. Such a path names a directory even
  // where there is none yet, which the parents made below would then have created.
  std::error_code lookup;
  if (!target.has_filename() || std::filesystem::is_directory(target, lookup)) {
    return IoError("write", path, std::make_error_code(std::errc::is_a_directory));
  }
  if (target.has_parent_path()) {
    if (auto created = EnsureDirectory(target.parent_path()); !created) {
      return created;
    }
  }

  // Failures name `path`, which the caller knows, rather than the temporary file beside it or
  // the file a link leads to.
  const std::filesystem::path temporary = TemporarySibling(target);
  const auto discard = [&path, &temporary](std::string_view action, const std::error_code& reason) {
    std::error_code ignored;
    std::filesystem::remove(temporary, ignored);
    return IoError(action, path, reason);
  };
  {
    errno = 0;
    std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
    if (!stream) {
      return IoError("write", path, StreamFailure(errno));
    }
    errno = 0;
    stream.write(reinterpret_cast<const char*>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size()));
    // A close that fails (a full disk behind a network file system) leaves the file short too:
    // it must not replace the one there.
    stream.close();
    if (!stream) {
      return discard("write", StreamFailure(errno));
    }
  }

  if (const std::error_code failure = KeepPermissions(target, temporary); failure) {
    return discard("keep the permissions of", failure);
  }
  std::error_code error;
  std::filesystem::rename(temporary, target, error);
  if (error) {
    return discard("replace", error);
  }
  return {};
}

Expected<void> WriteFileAtomic(const std::filesystem::path& path, std::string_view text) {
  const auto* data = reinterpret_cast<const std::uint8_t*>(text.data());
  return WriteFileAtomic(path, std::span<const std::uint8_t>(data, text.size()));
}

}  // namespace dsb
