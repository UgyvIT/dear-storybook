#pragma once

// Where the workbench keeps its settings files. Natively they are files in the settings
// directory. The files of a web page live in memory and vanish with it, so in the browser each
// one is an entry of the page's localStorage instead, under its path.

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"

namespace dsb::app_ui {

/// The text stored at `path`, or nullopt when nothing is; a failure to read adds a line to
/// `warnings` and gives nullopt as well.
[[nodiscard]] std::optional<std::string> ReadStoredText(const std::filesystem::path& path,
                                                        std::vector<std::string>* warnings);

/// Stores `text` at `path`, creating its directory, and replaces what was there atomically, so
/// that a crash while saving leaves the previous text intact.
[[nodiscard]] Expected<void> StoreText(const std::filesystem::path& path, std::string_view text);

}  // namespace dsb::app_ui
