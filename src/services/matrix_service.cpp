#include "matrix_service.h"

#include <cstdint>
#include <format>
#include <utility>
#include <vector>

#include "dsb/core/mode_parser.h"
#include "dsb/harness/contact_sheet.h"
#include "dsb/harness/render_story.h"
#include "dsb/image/ops.h"

#include "lookup.h"
#include "render_setup.h"
#include "story_args.h"

namespace dsb::services {
namespace {

bool NoAxes(const ModeAxisLists& axes) {
  return axes.themes.empty() && axes.accents.empty() && axes.densities.empty()
         && axes.locales.empty() && axes.scales.empty() && axes.viewports.empty();
}

// The modes of the matrix: the params', else the story's test modes, else the project's.
Expected<std::vector<Mode>> MatrixModes(const StoryEntry& story,
                                        std::span<const std::string> default_modes,
                                        const MatrixParams& params, const ModeSpace& space) {
  if (!params.modes.empty() || !NoAxes(params.axes)) {
    return ExpandModeMatrix(params.modes, space, params.axes);
  }
  return ExpandModeMatrix(
      story.modes.empty() ? default_modes : std::span<const std::string>(story.modes), space);
}

// Renders the story in one mode of `config`. A failure is recorded in the cell, so one broken
// mode does not hide the others; its image stays empty and the sheet shows a placeholder.
MatrixCell RenderCell(const StoryEntry& story, harness::SessionConfig config, const Mode& mode,
                      const Json& args, const ModeSpace& space, Image& image) {
  MatrixCell cell{.mode = FormatMode(mode, space)};
  config.mode = mode;
  Expected<harness::RenderOutput> output =
      harness::RenderStory({.story = &story, .config = std::move(config), .args = args});
  if (!output) {
    cell.error = std::move(output).error();
    return cell;
  }
  cell.metrics = output->metrics;
  image = std::move(output->image);
  return cell;
}

Expected<Image> ComposeSheet(const StoryEntry& story, const std::vector<MatrixCell>& cells,
                             const std::vector<Image>& images, const MatrixParams& params) {
  std::vector<harness::ContactSheetCell> sheet_cells;
  sheet_cells.reserve(cells.size());
  for (std::size_t i = 0; i < cells.size(); ++i) {
    sheet_cells.push_back(
        {.image = &images[i],
         .caption = cells[i].error ? std::format("{} · failed", cells[i].mode) : cells[i].mode});
  }
  Expected<Image> sheet =
      harness::ComposeContactSheet(sheet_cells, {.columns = params.columns, .title = story.Path()});
  if (sheet && params.max_image_side > 0) {
    return DownscaleToFit(*sheet, params.max_image_side);
  }
  return sheet;
}

}  // namespace

Expected<void> CountCellPixels(std::uint64_t& covered, const Image& image, std::uint64_t limit) {
  covered += static_cast<std::uint64_t>(image.Width()) * static_cast<std::uint64_t>(image.Height());
  if (covered > limit) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("The modes' images cover more than the {} pixels a contact sheet "
                                 "can hold: render fewer modes, or smaller viewports or scales",
                                 limit));
  }
  return {};
}

Expected<MatrixResult> RenderModeMatrix(const Registry& registry, HostAdapter& adapter,
                                        std::span<const std::string> default_modes,
                                        const MatrixParams& params) {
  const Expected<const StoryEntry*> story = FindStory(registry, params.story);
  if (!story) {
    return Unexpected(story.error());
  }
  if (!params.setup.viewport.empty()) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("A matrix takes its viewports from the viewports axis, not one "
                                 "viewport for every mode: give '{}' as a viewport there",
                                 params.setup.viewport),
                     "viewport");
  }
  const ModeSpace space = adapter.Modes();
  const Expected<std::vector<Mode>> modes = MatrixModes(**story, default_modes, params, space);
  if (!modes) {
    return Unexpected(modes.error());
  }
  // The setup is the same in every mode: a mistake in it fails the call, not every cell.
  const Expected<harness::SessionConfig> config = ResolveSessionConfig({}, params.setup, adapter);
  if (!config) {
    return Unexpected(config.error());
  }
  if (auto args = StoryArgsWith(**story, params.setup.args); !args) {
    return Unexpected(std::move(args).error());
  }
  MatrixResult result{.story = (*story)->id};
  std::vector<Image> images(modes->size());
  std::uint64_t covered = 0;  // every image stays in memory until the sheet is drawn
  for (std::size_t i = 0; i < modes->size(); ++i) {
    result.cells.push_back(
        RenderCell(**story, *config, (*modes)[i], params.setup.args, space, images[i]));
    if (Expected<void> fits = CountCellPixels(covered, images[i]); !fits) {
      return Unexpected(std::move(fits).error());
    }
  }
  Expected<Image> sheet = ComposeSheet(**story, result.cells, images, params);
  if (!sheet) {
    return Unexpected(std::move(sheet).error());
  }
  result.sheet = std::move(sheet).value();
  return result;
}

}  // namespace dsb::services
