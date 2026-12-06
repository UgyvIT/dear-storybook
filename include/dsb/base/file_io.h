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
/// link stays. Missing parent directories are created.
[[nodiscard]] Expected<void> WriteFileAtomic(const std::filesystem::path& path,
                                             std::span<const std::uint8_t> bytes);
[[nodiscard]] Expected<void> WriteFileAtomic(const std::filesystem::path& path,
                                             std::string_view text);

/// Creates `path` and its missing parents; succeeds if it already exists as a directory.
[[nodiscard]] Expected<void> EnsureDirectory(const std::filesystem::path& path);

}  // namespace dsb
