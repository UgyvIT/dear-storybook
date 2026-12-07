#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"

namespace dsb {

/// Reads a whole file as bytes. Errors carry the path as context.
[[nodiscard]] Expected<std::vector<std::uint8_t>> ReadBinaryFile(const std::filesystem::path& path);

/// Reads a whole file as text (no newline translation).
[[nodiscard]] Expected<std::string> ReadTextFile(const std::filesystem::path& path);

/// Writes a file so that readers never observe partial content: the data goes to a temporary
/// sibling which then replaces the target by rename, taking over the permissions of the file
/// it replaces. A symbolic link is written through: the file it leads to is replaced, and the
/// link stays. Missing parent directories are created, and one that cannot be is the context of
/// its error; every other error carries `path` as given, never the temporary file or the file a
/// link leads to.
[[nodiscard]] Expected<void> WriteFileAtomic(const std::filesystem::path& path,
                                             std::span<const std::uint8_t> bytes);
[[nodiscard]] Expected<void> WriteFileAtomic(const std::filesystem::path& path,
                                             std::string_view text);

/// Creates `path` and its missing parents; succeeds if it already exists as a directory.
[[nodiscard]] Expected<void> EnsureDirectory(const std::filesystem::path& path);

/// Whether this process may write `path`: change the file, or create files in the directory.
/// Asked of the system without opening anything (access(2), which weighs ownership and access
/// control lists), so that a check made often looks like no write to a file watcher. Windows
/// cannot tell without trying: there a file is opened for appending, which changes nothing, and
/// a directory counts as writable. False for a path that does not exist.
[[nodiscard]] bool IsWritable(const std::filesystem::path& path);

}  // namespace dsb
