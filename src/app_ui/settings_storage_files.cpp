// The settings files as files: every platform but the browser.

#include <filesystem>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "dsb/base/file_io.h"

#include "settings_storage.h"

namespace dsb::app_ui {

std::optional<std::string> ReadStoredText(const std::filesystem::path& path,
                                          std::vector<std::string>* warnings) {
  std::error_code error;
  if (!std::filesystem::exists(path, error)) {
    return std::nullopt;
  }
  Expected<std::string> text = ReadTextFile(path);
  if (!text) {
    if (warnings != nullptr) {
      warnings->push_back(std::format("Could not read the settings: {}", text.error().ToString()));
    }
    return std::nullopt;
  }
  return std::move(*text);
}

Expected<void> StoreText(const std::filesystem::path& path, std::string_view text) {
  if (Expected<void> created = EnsureDirectory(path.parent_path()); !created) {
    return created;
  }
  return WriteFileAtomic(path, text);
}

}  // namespace dsb::app_ui
