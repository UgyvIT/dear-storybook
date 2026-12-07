#include "diff_service.h"

#include <array>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/core/mode_parser.h"
#include "dsb/harness/contact_sheet.h"
#include "dsb/snapshot/snapshot_store.h"
#include "dsb/snapshot/test_runner.h"

#include "lookup.h"
#include "mode_request.h"
#include "snapshot_tested.h"

namespace dsb::services {
namespace {

// The mode asked for, else (also for a blank one) the first mode the story is tested in.
Expected<Mode> DiffMode(const ProjectContext& project, const StoryEntry& story,
                        std::string_view mode, const ModeSpace& space) {
  if (!IsBlankModeEntry(mode)) {
    return ParseMode(mode, space);
  }
  Expected<std::vector<Mode>> defaults = ExpandDefaultModes(project.config->default_modes, space);
  if (!defaults) {
    return Unexpected(std::move(defaults).error());
  }
  Expected<std::vector<Mode>> modes =
      snapshot::TestModesFor(story, {.modes = std::move(defaults).value()}, space);
  if (!modes) {
    return Unexpected(std::move(modes).error());
  }
  return modes->empty() ? DefaultMode(space) : modes->front();
}

Expected<Image> LoadBaseline(const ProjectContext& project, const StoryEntry& story,
                             const std::string& mode_id, const std::string& mode) {
  const snapshot::SnapshotStore store(project.config->snapshot_dir);
  Expected<Image> baseline = store.Load(story.id, mode_id);
  if (!baseline && baseline.error().code == ErrorCode::kNotFound) {
    return Unexpected(Error{
        .code = ErrorCode::kNotFound,
        .message = std::format("'{}' has no baseline in mode '{}' yet; accept the current image "
                               "first (test --update-baselines, or accept_baseline)",
                               story.id, mode),
        .context = store.PathFor(story.id, mode_id).string()});
  }
  return baseline;
}

Expected<Image> Triptych(const StoryEntry& story, const std::string& mode, const Image& baseline,
                         const Image& actual, const DiffResult& diff) {
  const std::array<harness::ContactSheetCell, 3> cells{
      harness::ContactSheetCell{.image = &baseline, .caption = "baseline"},
      harness::ContactSheetCell{.image = &actual, .caption = "actual"},
      harness::ContactSheetCell{.image = &diff.diff_image,
                                .caption = diff.identical ? "identical" : "diff"}};
  return harness::ComposeContactSheet(
      cells, {.columns = 3, .title = std::format("{} · {}", story.Path(), mode)});
}

}  // namespace

Expected<DiffReport> DiffWithBaseline(const ProjectContext& project, const DiffParams& params) {
  const Expected<const StoryEntry*> found = FindStory(*project.registry, params.story);
  if (!found) {
    return Unexpected(found.error());
  }
  const StoryEntry& story = **found;
  if (Expected<void> tested = CheckSnapshotTested(story); !tested) {
    return Unexpected(std::move(tested).error());
  }
  const ModeSpace space = project.adapter->Modes();
  const Expected<Mode> mode = DiffMode(project, story, params.mode, space);
  if (!mode) {
    return Unexpected(mode.error());
  }
  const Expected<harness::RenderOutput> render =
      snapshot::RenderForSnapshot(story, *mode, project.adapter);
  if (!render) {
    return Unexpected(render.error());
  }
  DiffReport report{
      .story = story.id,
      .mode = FormatMode(*mode, space),
      .mode_id = ModeId(*mode),
      .baseline_path =
          snapshot::SnapshotStore(project.config->snapshot_dir).PathFor(story.id, ModeId(*mode)),
      .options = snapshot::EffectiveDiffOptions(project.config->diff, story.snapshot)};
  const Expected<Image> baseline = LoadBaseline(project, story, report.mode_id, report.mode);
  if (!baseline) {
    return Unexpected(baseline.error());
  }
  report.diff = Compare(*baseline, render->image, report.options);
  Expected<Image> triptych = Triptych(story, report.mode, *baseline, render->image, report.diff);
  if (!triptych) {
    return Unexpected(std::move(triptych).error());
  }
  report.triptych = std::move(triptych).value();
  report.diff.diff_image = {};  // shown in the triptych
  return report;
}

}  // namespace dsb::services
