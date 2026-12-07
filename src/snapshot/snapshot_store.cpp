#include "dsb/snapshot/snapshot_store.h"

#include <algorithm>
#include <filesystem>
#include <format>
#include <iterator>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "dsb/base/error.h"
#include "dsb/image/png.h"

namespace dsb::snapshot {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kBaselineExtension = ".png";

bool IsIdCharacter(char c) noexcept {
  return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_';
}

bool IsValidId(std::string_view id) noexcept {
  return !id.empty() && id.size() <= kMaxSnapshotIdLength && id.front() != '.'
         && std::ranges::all_of(id, IsIdCharacter);
}

Expected<void> CheckId(std::string_view what, std::string_view id) {
  if (IsValidId(id)) {
    return {};
  }
  return MakeError(ErrorCode::kInvalidArgument,
                   std::format("Invalid {} '{}': use 1 to {} characters from a-z, 0-9, '-', '.' "
                               "and '_', not starting with '.'",
                               what, id, kMaxSnapshotIdLength));
}

Unexpected<Error> DirectoryError(std::string_view action, const fs::path& path,
                                 const std::error_code& error) {
  return MakeError(ErrorCode::kIo,
                   std::format("Cannot {} snapshot directory: {}", action, error.message()),
                   path.generic_string());
}

// Appends the baselines of one story directory to `keys`.
Expected<void> ListStory(const fs::path& directory, const std::string& story_id,
                         std::vector<SnapshotKey>& keys) {
  std::error_code error;
  for (fs::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
    const fs::path& file = it->path();
    std::error_code type_error;
    if (file.extension() != kBaselineExtension || !it->is_regular_file(type_error)) {
      continue;
    }
    std::string mode_id = file.stem().string();
    if (IsValidId(mode_id)) {
      keys.push_back({.story_id = story_id, .mode_id = std::move(mode_id)});
    }
  }
  if (error) {
    return DirectoryError("read", directory, error);
  }
  return {};
}

}  // namespace

Expected<void> ValidateSnapshotKey(std::string_view story_id, std::string_view mode_id) {
  if (Expected<void> story = CheckId("story id", story_id); !story) {
    return story;
  }
  return CheckId("mode id", mode_id);
}

SnapshotStore::SnapshotStore(fs::path root) : root_(std::move(root)) {}

fs::path SnapshotStore::PathFor(std::string_view story_id, std::string_view mode_id) const {
  fs::path path = root_ / fs::path(story_id);
  path /= std::string(mode_id) + std::string(kBaselineExtension);
  return path;
}

Expected<Image> SnapshotStore::Load(std::string_view story_id, std::string_view mode_id) const {
  if (Expected<void> valid = ValidateSnapshotKey(story_id, mode_id); !valid) {
    return Unexpected(std::move(valid).error());
  }
  const fs::path path = PathFor(story_id, mode_id);
  Expected<Image> image = ReadPngFile(path);
  if (!image && image.error().code == ErrorCode::kNotFound) {
    return MakeError(ErrorCode::kNotFound,
                     std::format("No baseline for story '{}' in mode '{}'", story_id, mode_id),
                     path.generic_string());
  }
  return image;
}

Expected<void> SnapshotStore::Save(std::string_view story_id, std::string_view mode_id,
                                   const Image& image) const {
  if (Expected<void> valid = ValidateSnapshotKey(story_id, mode_id); !valid) {
    return valid;
  }
  if (image.Empty()) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("Cannot save an empty baseline for story '{}' in mode '{}'",
                                 story_id, mode_id));
  }
  return WritePngFile(PathFor(story_id, mode_id), image);
}

Expected<std::vector<SnapshotKey>> SnapshotStore::List() const {
  std::vector<SnapshotKey> keys;
  std::error_code error;
  if (!fs::exists(root_, error)) {
    if (error) {
      return DirectoryError("access", root_, error);
    }
    return keys;
  }
  for (fs::directory_iterator it(root_, error), end; !error && it != end; it.increment(error)) {
    std::error_code type_error;
    const std::string story_id = it->path().filename().string();
    if (!IsValidId(story_id) || !it->is_directory(type_error)) {
      continue;
    }
    if (Expected<void> listed = ListStory(it->path(), story_id, keys); !listed) {
      return Unexpected(std::move(listed).error());
    }
  }
  if (error) {
    return DirectoryError("read", root_, error);
  }
  std::ranges::sort(keys);
  return keys;
}

Expected<std::vector<SnapshotKey>> SnapshotStore::FindOrphans(
    std::span<const SnapshotKey> expected) const {
  Expected<std::vector<SnapshotKey>> stored = List();
  if (!stored) {
    return stored;
  }
  std::vector<SnapshotKey> wanted(expected.begin(), expected.end());
  std::ranges::sort(wanted);
  std::vector<SnapshotKey> orphans;
  std::ranges::set_difference(*stored, wanted, std::back_inserter(orphans));
  return orphans;
}

}  // namespace dsb::snapshot
