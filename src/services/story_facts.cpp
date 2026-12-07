#include "story_facts.h"

#include <format>
#include <string>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"

#include "markdown.h"

namespace dsb::services {
namespace {

std::vector<std::string> BudgetLimits(const Budget& budget) {
  std::vector<std::string> limits;
  if (budget.max_render_ms) {
    limits.push_back(std::format("{} ms render", *budget.max_render_ms));
  }
  if (budget.max_vertices) {
    limits.push_back(std::format("{} vertices", *budget.max_vertices));
  }
  if (budget.max_draw_commands) {
    limits.push_back(std::format("{} draw commands", *budget.max_draw_commands));
  }
  return limits;
}

std::vector<std::string> SnapshotSettings(const SnapshotOptions& snapshot) {
  if (snapshot.skip) {
    return {snapshot.skip_reason.empty()
                ? std::string("snapshot skipped")
                : std::format("snapshot skipped: {}", snapshot.skip_reason)};
  }
  std::vector<std::string> settings;
  if (snapshot.threshold) {
    settings.push_back(std::format("snapshot threshold {}", *snapshot.threshold));
  }
  if (snapshot.max_diff_ratio) {
    settings.push_back(std::format("up to {} of pixels may differ", *snapshot.max_diff_ratio));
  }
  if (snapshot.max_diff_pixels) {
    settings.push_back(std::format("up to {} pixels may differ", *snapshot.max_diff_pixels));
  }
  return settings;
}

}  // namespace

std::vector<std::string> StoryFacts(const StoryEntry& story) {
  std::vector<std::string> facts;
  if (!story.modes.empty()) {
    std::vector<std::string> modes;
    modes.reserve(story.modes.size());
    for (const std::string& mode : story.modes) {
      modes.push_back(markdown::Code(mode));  // a mode contains commas, so each is set apart
    }
    facts.push_back("test modes: " + Join(modes, ", "));
  }
  if (const std::vector<std::string> limits = BudgetLimits(story.budget); !limits.empty()) {
    facts.push_back("budget: at most " + Join(limits, ", "));
  }
  for (std::string& setting : SnapshotSettings(story.snapshot)) {
    facts.push_back(std::move(setting));
  }
  if (story.play) {
    facts.emplace_back("play script");
  }
  if (story.has_custom_render) {
    facts.emplace_back("own render function");
  }
  return facts;
}

}  // namespace dsb::services
