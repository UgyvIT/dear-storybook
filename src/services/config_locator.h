#pragma once

#include <filesystem>

#include "dsb/base/expected.h"
#include "dsb/services/project_config.h"

namespace dsb::services {

/// The config file `locator` selects (see ConfigLocator), or an empty path when there is none.
/// Fails when the explicit path does not name an existing file.
[[nodiscard]] Expected<std::filesystem::path> FindConfigFile(const ConfigLocator& locator);

/// The first dearstorybook.json in `start` or one of its parents, or an empty path.
[[nodiscard]] std::filesystem::path SearchUpwards(const std::filesystem::path& start);

}  // namespace dsb::services
