#include "story_file.h"

#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include "dsb/base/file_io.h"

#include "confinement.h"

namespace dsb::services {
namespace {

namespace fs = std::filesystem;

#ifdef __EMSCRIPTEN__
constexpr bool kInWebPage = true;
#else
constexpr bool kInWebPage = false;
#endif

Unexpected<Error> Refused(std::string message, std::string context) {
  return MakeError(ErrorCode::kFailedPrecondition, std::move(message), std::move(context));
}

// The canonical form of an existing path; `what` names it in the errors.
Expected<fs::path> Canonical(const fs::path& path, std::string_view what) {
  std::error_code error;
  fs::path canonical = fs::canonical(path, error);
  if (error == std::errc::no_such_file_or_directory) {
    return MakeError(ErrorCode::kNotFound,
                     std::format("The {} {} does not exist", what, path.string()), path.string());
  }
  if (error) {
    return MakeError(
        ErrorCode::kIo,
        std::format("Cannot resolve the {} {}: {}", what, path.string(), error.message()),
        path.string());
  }
  return canonical;
}

}  // namespace

// Asked without writing anything (see IsWritable: on Windows by opening the file for appending):
// the save dialog asks on every keystroke.
Expected<void> EnsureWritable(const fs::path& file) {
  if (!IsWritable(file)) {
    return Refused(std::format("The story file {} is read-only; make it writable (or check it "
                               "out) to save stories into it",
                               file.string()),
                   file.string());
  }
  // The new content is written beside the file, then renamed over it.
  if (const fs::path directory = file.parent_path(); !IsWritable(directory)) {
    return Refused(std::format("The directory {} of the story file is read-only; saving writes "
                               "the new file in it, so make it writable",
                               directory.string()),
                   directory.string());
  }
  return {};
}

Expected<fs::path> ResolveStoryFile(const ComponentEntry& component, const ProjectConfig& config) {
  if constexpr (kInWebPage) {
    // A page has only its in-memory file system: the project's files are not there.
    return Refused(
        "A web page cannot write the story files: copy the code into the story file, "
        "or save from the native workbench",
        component.title);
  }
  if (config.stories_dir.empty()) {
    return Refused("Saving stories is not enabled: set storiesDir in dearstorybook.json",
                   config.config_file.string());
  }
  if (component.source_file.empty()) {
    return Refused(std::format("The file declaring '{}' is unknown", component.title),
                   component.title);
  }
  fs::path recorded(component.source_file);
  if (recorded.is_relative()) {
    recorded = config.root / recorded;
  }
  const Expected<fs::path> stories_dir = Canonical(config.stories_dir, "storiesDir");
  if (!stories_dir) {
    return Unexpected(stories_dir.error());
  }
  Expected<fs::path> file = Canonical(recorded, "story file");
  if (!file) {
    return Unexpected(std::move(file).error());
  }
  std::error_code error;
  if (!fs::is_regular_file(*file, error)) {
    return Refused(std::format("The story file {} is not a regular file", file->string()),
                   file->string());
  }
  if (Expected<void> inside = EnsureWithin(*stories_dir, *file); !inside) {
    if (inside.error().code != ErrorCode::kFailedPrecondition) {
      return Unexpected(std::move(inside).error());
    }
    return Refused(std::format("The story file {} is outside storiesDir ({})", file->string(),
                               stories_dir->string()),
                   file->string());
  }
  return file;
}

}  // namespace dsb::services
