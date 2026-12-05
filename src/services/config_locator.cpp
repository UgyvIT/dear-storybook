#include "config_locator.h"

#include <format>
#include <system_error>

namespace dsb::services {
namespace {

bool IsFile(const std::filesystem::path& path) {
  std::error_code error;
  return std::filesystem::is_regular_file(path, error);
}

std::filesystem::path Absolute(const std::filesystem::path& path) {
  std::error_code error;
  std::filesystem::path absolute = std::filesystem::absolute(path, error);
  return error ? path.lexically_normal() : absolute.lexically_normal();
}

}  // namespace

std::filesystem::path SearchUpwards(const std::filesystem::path& start) {
  for (std::filesystem::path directory = Absolute(start); !directory.empty();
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

Expected<std::filesystem::path> FindConfigFile(const ConfigLocator& locator) {
  if (!locator.explicit_path.empty()) {
    if (!IsFile(locator.explicit_path)) {
      return Unexpected(
          Error{.code = ErrorCode::kNotFound,
                .message = std::format("No config file at '{}'", locator.explicit_path.string()),
                .context = locator.explicit_path.string()});
    }
    return Absolute(locator.explicit_path);
  }
  if (!locator.baked_default.empty() && IsFile(locator.baked_default)) {
    return Absolute(locator.baked_default);
  }
  return SearchUpwards(locator.start_dir.empty() ? std::filesystem::path(".") : locator.start_dir);
}

}  // namespace dsb::services
