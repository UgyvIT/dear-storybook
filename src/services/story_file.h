#pragma once

#include <filesystem>

#include "dsb/base/expected.h"
#include "dsb/core/registry.h"
#include "dsb/services/project_config.h"

namespace dsb::services {

/// The story file that saved stories of `component` are appended to: the file declaring it
/// (ComponentEntry::source_file, relative paths taken from the project root), canonical, so
/// that `..` segments and symbolic links are resolved. The path comes from the registry,
/// never from a request, and must name a regular file strictly inside the project's
/// storiesDir; the caller writes to the returned path, not to the recorded one.
///
/// Fails with kFailedPrecondition when the config sets no storiesDir, when the component's
/// file is unknown, and when the file is not a regular file inside storiesDir; with kNotFound
/// (the path as context) when the file or storiesDir does not exist; with kIo when a path
/// cannot be resolved for another reason.
[[nodiscard]] Expected<std::filesystem::path> ResolveStoryFile(const ComponentEntry& component,
                                                               const ProjectConfig& config);

/// Fails with kFailedPrecondition when `file`, an existing story file, may not be written:
/// read-only, as a version control system that locks files leaves it. The atomic write that
/// appends to it would replace it anyway wherever its directory is writable.
[[nodiscard]] Expected<void> EnsureWritable(const std::filesystem::path& file);

}  // namespace dsb::services
