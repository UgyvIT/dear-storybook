#include "confinement.h"

#include <algorithm>
#include <filesystem>
#include <format>
#include <system_error>

namespace dsb::services {
namespace {

// An empty path, or one made absolute against a working directory that is gone, fails here:
// weakly_canonical would turn the empty result into an empty root that every path is inside.
Expected<std::filesystem::path> Resolve(const std::filesystem::path& path) {
  std::error_code error;
  const std::filesystem::path absolute = std::filesystem::absolute(path, error);
  std::filesystem::path resolved;
  if (!error) {
    resolved = std::filesystem::weakly_canonical(absolute, error);
  }
  if (error) {
    return Unexpected(Error{.code = ErrorCode::kIo,
                            .message = std::format("Cannot resolve the path: {}", error.message()),
                            .context = path.string()});
  }
  if (!resolved.has_filename()) {
    resolved = resolved.parent_path();  // "dir/" -> "dir", so that its parts compare
  }
  return resolved;
}

}  // namespace

Expected<void> EnsureWithin(const std::filesystem::path& root, const std::filesystem::path& path) {
  const Expected<std::filesystem::path> inside = Resolve(root);
  if (!inside) {
    return Unexpected(inside.error());
  }
  const Expected<std::filesystem::path> target = Resolve(path);
  if (!target) {
    return Unexpected(target.error());
  }
  const auto [root_end, target_rest] =
      std::mismatch(inside->begin(), inside->end(), target->begin(), target->end());
  if (root_end != inside->end() || target_rest == target->end()) {
    return Unexpected(
        Error{.code = ErrorCode::kFailedPrecondition,
              .message = std::format("Refusing to write outside {}", inside->string()),
              .context = target->string()});
  }
  return {};
}

}  // namespace dsb::services
