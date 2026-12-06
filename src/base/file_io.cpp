#include "dsb/base/file_io.h"

#include <atomic>
#include <format>
#include <fstream>
#include <ios>
#include <iterator>
#include <random>
#include <system_error>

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

// A sibling name unique within this process and unlikely to collide across processes.
std::filesystem::path TemporarySibling(const std::filesystem::path& path) {
  static std::atomic<std::uint64_t> counter{0};
  static const std::uint64_t kProcessSalt = std::random_device{}();
  std::filesystem::path temporary = path;
  temporary += std::format(".tmp-{:x}-{}", kProcessSalt, counter.fetch_add(1));
  return temporary;
}

template <class Container>
Expected<Container> ReadFile(const std::filesystem::path& path) {
  std::error_code error;
  // A directory opens as a file on POSIX systems; reading it then fails (libstdc++) or finds
  // nothing (libc++).
  if (std::filesystem::is_directory(path, error)) {
    return IoError("read", path, std::make_error_code(std::errc::is_a_directory));
  }
  std::ifstream stream(path, std::ios::binary);
  if (!stream) {
    if (!std::filesystem::exists(path, error)) {
      return MakeError(ErrorCode::kNotFound, "File does not exist", PathContext(path));
    }
    return IoError("open", path);
  }
  try {
    Container data{std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
    if (stream.bad()) {
      return IoError("read", path);
    }
    return data;
  } catch (const std::ios_base::failure&) {
    return IoError("read", path);  // libstdc++ throws on a failed read, whatever the mask says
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

Expected<void> WriteFileAtomic(const std::filesystem::path& path,
                               std::span<const std::uint8_t> bytes) {
  if (path.has_parent_path()) {
    if (auto created = EnsureDirectory(path.parent_path()); !created) {
      return created;
    }
  }

  const std::filesystem::path temporary = TemporarySibling(path);
  {
    std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
    if (!stream) {
      return IoError("create", temporary);
    }
    stream.write(reinterpret_cast<const char*>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size()));
    stream.flush();
    if (!stream) {
      std::error_code ignored;
      std::filesystem::remove(temporary, ignored);
      return IoError("write", temporary);
    }
  }

  std::error_code error;
  std::filesystem::rename(temporary, path, error);
  if (error) {
    std::error_code ignored;
    std::filesystem::remove(temporary, ignored);
    return IoError("replace", path, error);
  }
  return {};
}

Expected<void> WriteFileAtomic(const std::filesystem::path& path, std::string_view text) {
  const auto* data = reinterpret_cast<const std::uint8_t*>(text.data());
  return WriteFileAtomic(path, std::span<const std::uint8_t>(data, text.size()));
}

}  // namespace dsb
