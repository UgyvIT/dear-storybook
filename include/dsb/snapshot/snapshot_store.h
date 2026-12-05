#pragma once

#include <compare>
#include <cstddef>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/image/image.h"

namespace dsb::snapshot {

/// The address of one baseline: the story it shows and the mode it was drawn in.
struct SnapshotKey {
  std::string story_id{};  ///< "display-status-badge--long-text" (StoryEntry::id).
  std::string mode_id{};   ///< "dark-normal-100" (ModeId()).

  auto operator<=>(const SnapshotKey&) const = default;
};

/// The longest story or mode id a baseline may have. Keeps every file derived from a mode id
/// (`<mode-id>.actual.png`, `<mode-id>.diff.png`) within the 255-byte name limit of common file
/// systems.
inline constexpr std::size_t kMaxSnapshotIdLength = 200;

/// Checks that a story id and a mode id can name a baseline file: each must be 1 to
/// kMaxSnapshotIdLength characters from a-z, 0-9, '-', '.' and '_', and must not start with
/// '.'. Ids made by MakeStoryId() and ModeId() always qualify. The check keeps ids that arrive
/// in requests (CLI, MCP) from reaching outside the store, and keeps names lower case so they
/// cannot collide on case-insensitive file systems.
[[nodiscard]] Expected<void> ValidateSnapshotKey(std::string_view story_id,
                                                 std::string_view mode_id);

/// The baseline images of a storybook, one PNG per story and mode, laid out as
/// `<root>/<story-id>/<mode-id>.png` so that baselines are plain files that review well in git.
///
/// The store holds only a path; every call goes to the file system, so several stores (or
/// processes) may share a root. Writes are atomic: a reader never sees half a PNG.
class SnapshotStore {
 public:
  /// A store rooted at `root`, which need not exist yet; Save creates it. A relative root is
  /// resolved against the working directory on each call.
  explicit SnapshotStore(std::filesystem::path root);

  /// The directory holding the baselines.
  [[nodiscard]] const std::filesystem::path& Root() const noexcept { return root_; }

  /// Where the baseline of a story in a mode lives (or would live). Only builds the path: the
  /// ids are not validated here (see ValidateSnapshotKey), so pass ids from the registry and
  /// ModeId(), or validate first.
  [[nodiscard]] std::filesystem::path PathFor(std::string_view story_id,
                                              std::string_view mode_id) const;

  /// Reads a baseline. Fails with kNotFound when there is none, kInvalidArgument for ids that
  /// fail ValidateSnapshotKey, and with the decoder's error for a file that is not a PNG.
  [[nodiscard]] Expected<Image> Load(std::string_view story_id, std::string_view mode_id) const;

  /// Writes (or replaces) a baseline, creating missing directories. Fails for invalid ids, an
  /// empty image, or when the file cannot be written.
  [[nodiscard]] Expected<void> Save(std::string_view story_id, std::string_view mode_id,
                                    const Image& image) const;

  /// Every baseline in the store, sorted by story id, then mode id. A missing root holds none.
  /// Only `<root>/<story-id>/<mode-id>.png` files with valid ids count; anything else (a
  /// README, a stray file at the root, upper-case names) is not the store's and is ignored.
  /// Fails when the root or one of its directories cannot be read.
  [[nodiscard]] Expected<std::vector<SnapshotKey>> List() const;

  /// The baselines in the store that are not in `expected`, sorted like List(): left behind by
  /// renamed or deleted stories, or by modes no longer tested. Keys in `expected` without a
  /// baseline are not reported here (the test runner reports them as missing).
  [[nodiscard]] Expected<std::vector<SnapshotKey>> FindOrphans(
      std::span<const SnapshotKey> expected) const;

 private:
  std::filesystem::path root_;
};

}  // namespace dsb::snapshot
