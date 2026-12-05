#pragma once

#include <filesystem>

#include "dsb/base/expected.h"

namespace dsb::services {

/// Checks that `path` lies inside `root` once both are resolved, so that neither `..`
/// segments nor symbolic links (in the parts that exist) lead out. Relative paths are
/// resolved against the working directory. Every file the services write for a client
/// (baselines, saved stories) is checked with it first.
///
/// Fails with kFailedPrecondition when the path is outside (or is the root itself), and with
/// kIo when a path cannot be resolved.
[[nodiscard]] Expected<void> EnsureWithin(const std::filesystem::path& root,
                                          const std::filesystem::path& path);

}  // namespace dsb::services
