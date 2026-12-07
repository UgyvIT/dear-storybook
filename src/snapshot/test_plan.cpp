#include <set>
#include <string>
#include <utility>
#include <vector>

#include "dsb/core/mode_matrix.h"
#include "dsb/core/mode_parser.h"
#include "dsb/snapshot/test_runner.h"

namespace dsb::snapshot {
namespace {

// Keeps the first of modes that share a ModeId, since they would share a baseline file.
std::vector<Mode> UniqueByModeId(std::vector<Mode> modes) {
  std::set<std::string> seen;
  std::vector<Mode> unique;
  unique.reserve(modes.size());
  for (Mode& mode : modes) {
    if (seen.insert(ModeId(mode)).second) {
      unique.push_back(std::move(mode));
    }
  }
  return unique;
}

}  // namespace

DiffOptions EffectiveDiffOptions(const DiffOptions& defaults, const SnapshotOptions& story) {
  DiffOptions options = defaults;
  options.threshold = story.threshold.value_or(defaults.threshold);
  options.max_diff_ratio = story.max_diff_ratio.value_or(defaults.max_diff_ratio);
  options.max_diff_pixels = story.max_diff_pixels.value_or(defaults.max_diff_pixels);
  return options;
}

Expected<std::vector<Mode>> TestModesFor(const StoryEntry& story, const TestRunOptions& options,
                                         const ModeSpace& space) {
  if (!story.modes.empty() && !options.ignore_story_modes) {
    Expected<std::vector<Mode>> expanded = ExpandModeMatrix(story.modes, space);
    if (!expanded) {
      Error error = std::move(expanded).error();
      if (error.context.empty()) {
        error.context = story.id;
      }
      return Unexpected(std::move(error));
    }
    return UniqueByModeId(std::move(expanded).value());
  }
  if (options.modes.empty()) {
    return std::vector<Mode>{DefaultMode(space)};
  }
  return UniqueByModeId(options.modes);
}

Expected<harness::RenderOutput> RenderForSnapshot(const StoryEntry& story, const Mode& mode,
                                                  HostAdapter* adapter) {
  return harness::RenderStory({.story = &story, .config = {.mode = mode, .adapter = adapter}});
}

}  // namespace dsb::snapshot
