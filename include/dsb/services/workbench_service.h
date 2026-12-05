#pragma once

#include <memory>
#include <string>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/core/host_adapter.h"
#include "dsb/core/mode.h"
#include "dsb/core/registry.h"
#include "dsb/services/dto.h"
#include "dsb/services/project_config.h"

namespace dsb::services {

/// The one facade behind the CLI commands, every MCP tool and the GUI's data. It holds the
/// logic; the front ends only parse their input, call one method and present the result, so
/// the same question gets the same answer everywhere.
///
/// Errors are recoverable and say what to correct: an unknown id is kNotFound and names the
/// closest known one.
class WorkbenchService {
 public:
  /// `registry` must outlive the service. Without an `adapter` the built-in one is used.
  WorkbenchService(const Registry& registry, std::unique_ptr<HostAdapter> adapter,
                   ProjectConfig config);
  WorkbenchService(const WorkbenchService&) = delete;
  WorkbenchService& operator=(const WorkbenchService&) = delete;
  WorkbenchService(WorkbenchService&&) = delete;
  WorkbenchService& operator=(WorkbenchService&&) = delete;
  ~WorkbenchService();

  [[nodiscard]] ListComponentsResult ListComponents(const ListFilter& filter) const;
  [[nodiscard]] ListStoriesResult ListStories(const ListFilter& filter) const;
  /// Docs, args schema and values, sibling stories, test modes, budget and snapshot settings.
  [[nodiscard]] Expected<StoryInfo> GetStory(std::string_view story_id) const;
  /// The JSON Schema of a component's args (defaults: the props' own) or of a story's
  /// (defaults: the story's initial args). Story ids are tried first.
  [[nodiscard]] Expected<Json> Schema(std::string_view component_or_story_id) const;
  /// The component's Markdown reference (see ComponentDocsMarkdown), by id or title.
  [[nodiscard]] Expected<std::string> ComponentDocs(std::string_view component_id) const;
  /// The component contract followed by the project's conventions file.
  [[nodiscard]] std::string Conventions() const;

  /// Draws a story once, deterministically: the same params give the same image. Fails for an
  /// unknown story, a mode, state or background the host does not know, args that do not fit
  /// the props, and a story that fails while drawing (a failed IM_ASSERT, an exception).
  [[nodiscard]] Expected<RenderResult> Render(const RenderParams& params) const;
  /// Draws a story in every mode of a matrix and composes one captioned contact sheet. A mode
  /// in which the story fails is recorded in its cell rather than failing the call.
  [[nodiscard]] Expected<MatrixResult> RenderMatrix(const MatrixParams& params) const;

  /// The values the host adapter supports on each mode axis.
  [[nodiscard]] ModeSpace Modes() const;
  [[nodiscard]] const ProjectConfig& Config() const noexcept { return config_; }
  [[nodiscard]] const Registry& Stories() const noexcept { return *registry_; }

 private:
  const Registry* registry_;  // never null
  std::unique_ptr<HostAdapter> adapter_;
  ProjectConfig config_;
};

}  // namespace dsb::services
