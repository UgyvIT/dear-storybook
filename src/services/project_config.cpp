#include "dsb/services/project_config.h"

#include <algorithm>
#include <array>
#include <system_error>
#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/base/file_io.h"

#include "config_locator.h"
#include "config_sections.h"
#include "mode_request.h"

namespace dsb::services {
namespace {

constexpr std::array<std::string_view, 9> kRootKeys{
    "$schema", "snapshotDir", "outputDir", "conventionsFile", "storiesDir", "defaultModes",
    "diff",    "build",       "mcp"};

std::filesystem::path AbsoluteDirectory(const std::filesystem::path& path) {
  std::error_code error;
  const std::filesystem::path absolute =
      std::filesystem::absolute(path.empty() ? std::filesystem::path(".") : path, error);
  return (error ? path : absolute).lexically_normal();
}

ProjectConfig Defaults(const std::filesystem::path& root,
                       const std::filesystem::path& default_snapshot_dir) {
  ProjectConfig config;
  config.root = root;
  config.snapshot_dir = default_snapshot_dir.empty() ? root / "__snapshots__"
                                                     : AbsoluteDirectory(default_snapshot_dir);
  config.output_dir = root / ".dearstorybook" / "out";
  config.default_modes = DefaultTestModes();
  config.build.cwd = root;
  return config;
}

Expected<void> ReadModes(const JsonObjectReader& reader, std::vector<std::string>& modes) {
  if (!reader.Has("defaultModes")) {
    return {};
  }
  Expected<std::vector<std::string>> read = reader.StringArray("defaultModes");
  if (!read) {
    return Unexpected(std::move(read).error());
  }
  // Blank entries name no mode: a list of them expands to the default mode alone.
  if (std::ranges::all_of(*read, IsBlankModeEntry)) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = "'/defaultModes' must name at least one mode",
                            .context = "/defaultModes"});
  }
  modes = std::move(read).value();
  return {};
}

Expected<void> ReadPaths(const JsonObjectReader& reader, const std::filesystem::path& root,
                         ProjectConfig& config) {
  for (const auto& [key, path] :
       {std::pair{"snapshotDir", &config.snapshot_dir}, std::pair{"outputDir", &config.output_dir},
        std::pair{"conventionsFile", &config.conventions_file},
        std::pair{"storiesDir", &config.stories_dir}}) {
    if (Expected<void> read = ReadPath(reader, key, root, *path); !read) {
      return read;
    }
  }
  // An empty outputDir writes no evidence and an empty storiesDir appends nowhere, but
  // baselines need a place: an empty snapshotDir would put them under the working directory.
  if (config.snapshot_dir.empty()) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = "'/snapshotDir' must name a directory; leave it out for "
                                       "the default",
                            .context = "/snapshotDir"});
  }
  return {};
}

}  // namespace

std::vector<std::string> DefaultTestModes() {
  return {"dark", "light", "dark,compact", "dark,spacious", "dark,150", "dark,200"};
}

Expected<ProjectConfig> ParseProjectConfig(const Json& document, const std::filesystem::path& root,
                                           const std::filesystem::path& default_snapshot_dir) {
  const Expected<JsonObjectReader> reader = JsonObjectReader::Strict(document, kRootKeys);
  if (!reader) {
    return Unexpected(reader.error());
  }
  const std::filesystem::path base = AbsoluteDirectory(root);
  ProjectConfig config = Defaults(base, default_snapshot_dir);
  for (Expected<void> step :
       {ReadPaths(*reader, base, config), ReadModes(*reader, config.default_modes),
        ReadDiffSection(document, config.diff), ReadBuildSection(document, base, config.build),
        ReadMcpSection(document, config.mcp_image_max_side)}) {
    if (!step) {
      return Unexpected(std::move(step).error());
    }
  }
  return config;
}

Expected<ProjectConfig> LoadProjectConfig(const ConfigLocator& locator) {
  const Expected<std::filesystem::path> file = FindConfigFile(locator);
  if (!file) {
    return Unexpected(file.error());
  }
  if (file->empty()) {
    return Defaults(AbsoluteDirectory(locator.start_dir), locator.default_snapshot_dir);
  }
  const Expected<std::string> text = ReadTextFile(*file);
  if (!text) {
    return Unexpected(text.error());
  }
  Expected<Json> document = ParseJson(*text);
  if (!document) {
    Error error = std::move(document).error();
    error.context = file->string();
    return Unexpected(std::move(error));
  }
  Expected<ProjectConfig> config =
      ParseProjectConfig(*document, file->parent_path(), locator.default_snapshot_dir);
  if (config) {
    config->config_file = *file;
  } else {
    config.error().message += " in " + file->string();
  }
  return config;
}

}  // namespace dsb::services
