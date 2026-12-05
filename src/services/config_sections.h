#pragma once

#include <filesystem>
#include <span>
#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/services/project_config.h"

namespace dsb::services {

// Readers for dearstorybook.json. Each reads one member of the root object into its out
// parameter, keeps the default when the member is missing, and fails like ParseProjectConfig.

/// The reader of `object` at `pointer`, after checking that it is an object with no members
/// outside `known`.
[[nodiscard]] Expected<JsonObjectReader> ObjectAt(const Json& object, std::string pointer,
                                                  std::span<const std::string_view> known);

/// A path member resolved against `base` and normalized; empty stays empty.
[[nodiscard]] Expected<void> ReadPath(const JsonObjectReader& reader, std::string_view key,
                                      const std::filesystem::path& base,
                                      std::filesystem::path& path);

/// "diff": the snapshot comparison defaults.
[[nodiscard]] Expected<void> ReadDiffSection(const Json& root, DiffOptions& diff);
/// "build": the rebuild command; its cwd is relative to `base`.
[[nodiscard]] Expected<void> ReadBuildSection(const Json& root, const std::filesystem::path& base,
                                              BuildConfig& build);
/// "mcp": MCP limits.
[[nodiscard]] Expected<void> ReadMcpSection(const Json& root, int& image_max_side);

}  // namespace dsb::services
