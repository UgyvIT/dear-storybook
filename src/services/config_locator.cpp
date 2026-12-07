#include "config_locator.h"

#include <filesystem>
#include <format>
#include <system_error>

namespace dsb::services {
namespace {

bool IsFile(const std::filesystem::path& path) {
  std::error_code error;
  return std::filesystem::is_regular_file(path, error);
}

// The first dearstorybook.json in `start` or one of its parents, or an empty path.
std::filesystem::path SearchUpwards(const std::filesystem::path& start) {
  for (std::filesystem::path directory = AbsolutePath(start); !directory.empty();
       directory = directory.parent_path()) {
    const std::filesystem::path candidate = directory / kConfigFileName;
    if (IsFile(candidate)) {
      return candidate;
    }
    if (directory == directory.parent_path()) {
      break;  // the filesystem root
    }
  }
  return {};
}

}  // namespace

std::filesystem::path AbsolutePath(const std::filesystem::path& path) {
  std::error_code error;
  const std::filesystem::path absolute =
      std::filesystem::absolute(path.empty() ? std::filesystem::path(".") : path, error);
  return (error ? path : absolute).lexically_normal();
}

Expected<std::filesystem::path> FindConfigFile(const ConfigLocator& locator) {
  if (!locator.explicit_path.empty()) {
    if (!IsFile(locator.explicit_path)) {
      return Unexpected(
          Error{.code = ErrorCode::kNotFound,
                .message = std::format("No config file at '{}'", locator.explicit_path.string()),
                .context = locator.explicit_path.string()});
    }
    return AbsolutePath(locator.explicit_path);
  }
  if (!locator.baked_default.empty() && IsFile(locator.baked_default)) {
    return AbsolutePath(locator.baked_default);
  }
  return SearchUpwards(locator.start_dir);
}

}  // namespace dsb::services
