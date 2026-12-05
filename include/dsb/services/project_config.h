#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/image/diff.h"

namespace dsb::services {

/// The file LoadProjectConfig looks for.
inline constexpr std::string_view kConfigFileName = "dearstorybook.json";

/// How MCP's `reload` rebuilds the storybook.
struct BuildConfig {
  std::vector<std::string> command{};  ///< Program and arguments; empty: no rebuilding.
  std::filesystem::path cwd{};         ///< Where it runs; the project root by default.
  int timeout_sec = 600;

  bool operator==(const BuildConfig&) const = default;
};

/// Where a storybook keeps its files and how it tests them: dearstorybook.json with every
/// default filled in. All paths are absolute and normalized.
struct ProjectConfig {
  std::filesystem::path root{};          ///< The config file's directory, else the start directory.
  std::filesystem::path config_file{};   ///< Empty when no file was found.
  std::filesystem::path snapshot_dir{};  ///< Baselines; default <root>/__snapshots__.
  std::filesystem::path output_dir{};    ///< Test artifacts; default <root>/.dearstorybook/out.
  std::filesystem::path conventions_file{};  ///< Project rules for agents; empty: none.
  std::filesystem::path stories_dir{};       ///< Where saved stories go; empty: not allowed.
  std::vector<std::string> default_modes{};  ///< Mode expressions for `test`.
  DiffOptions diff{};
  BuildConfig build{};
  int mcp_image_max_side = 1024;  ///< MCP images are scaled down to fit this.

  bool operator==(const ProjectConfig&) const = default;
};

/// The modes `test` runs when neither the config nor the story names any: dark, light,
/// dark,compact, dark,spacious, dark,150 and dark,200.
[[nodiscard]] std::vector<std::string> DefaultTestModes();

/// Where the config comes from, by precedence: the explicit path (--config, which must exist),
/// the storybook's baked-in path (skipped when missing), the first dearstorybook.json found
/// from the start directory upwards; without any, every default, rooted at the start
/// directory.
struct ConfigLocator {
  std::filesystem::path explicit_path{};
  std::filesystem::path baked_default{};
  std::filesystem::path start_dir{};
  /// The storybook's SNAPSHOT_DIR, used when the config names no snapshotDir.
  std::filesystem::path default_snapshot_dir{};
};

/// Finds, reads and parses the project config (see ConfigLocator and ParseProjectConfig).
[[nodiscard]] Expected<ProjectConfig> LoadProjectConfig(const ConfigLocator& locator);

/// Reads a config document whose relative paths are relative to `root`. Members:
/// snapshotDir, outputDir, conventionsFile, storiesDir (strings), defaultModes (strings),
/// diff {threshold, ignoreAntialiasing, maxDiffRatio, maxDiffPixels},
/// build {command (strings), cwd, timeoutSec}, mcp {imageMaxSide}, and $schema (ignored).
/// Unknown members fail with the closest known name; wrong types and out-of-range values fail
/// with the member's JSON pointer as context.
[[nodiscard]] Expected<ProjectConfig> ParseProjectConfig(
    const Json& document, const std::filesystem::path& root,
    const std::filesystem::path& default_snapshot_dir = {});

}  // namespace dsb::services
