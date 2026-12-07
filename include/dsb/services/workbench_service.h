#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/core/host_adapter.h"
#include "dsb/core/mode.h"
#include "dsb/core/registry.h"
#include "dsb/harness/story_session.h"
#include "dsb/services/dto.h"
#include "dsb/services/log_store.h"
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
  /// Runs the smoke and snapshot tests against the project's baselines, writing evidence
  /// images to the output directory. Failing cases are part of the result, not errors; the
  /// call fails only for invalid params (modes, a filter that matches nothing).
  [[nodiscard]] Expected<snapshot::TestRunResult> RunTests(const TestParams& params,
                                                           const TestProgress& progress = {}) const;
  /// Renders a story as its snapshot test does and compares it with its baseline. Fails for an
  /// unknown story or mode, a story without snapshot tests, a story that fails to draw, and a
  /// missing baseline.
  [[nodiscard]] Expected<DiffReport> Diff(const DiffParams& params) const;
  /// Renders a story as its snapshot test does and makes the image the story's baseline in
  /// the mode, clearing the evidence an earlier failing run left. The caller decides whether
  /// writing is allowed (MCP's --allow-write); the service confines the write to the snapshot
  /// directory. Fails for an unknown story, a missing or invalid mode, a story without snapshot
  /// tests, a render that fails or draws nothing, and a failed write.
  [[nodiscard]] Expected<BaselineResult> AcceptBaseline(const AcceptBaselineParams& params) const;
  /// Turns a story's args, with `params.args` applied over them, into the code of a new story
  /// of the same component that inherits from it (see describe::BuildSavedStoryCode), and
  /// appends the code to the component's story file when `params.apply` is set. The caller
  /// decides whether writing is allowed (MCP's --allow-write, the GUI on canApply); the
  /// service only ever appends, and only to the file that declares the component, which must
  /// lie inside storiesDir. Without `apply`, a file that could not be appended to sets
  /// canApply to false with the reason instead of failing.
  ///
  /// Fails for an unknown story (kNotFound); args that do not fit the props, and a name that is
  /// empty, too long, not UTF-8, holds control characters or gives an id the component already
  /// has (kInvalidArgument); props whose type the code cannot name (kUnsupported). With
  /// `apply`, it also fails for a story file that is not set up, unknown, not a regular file,
  /// outside storiesDir or read-only, or that already holds the story or declares the variable
  /// it would be declared as (kFailedPrecondition); for a storiesDir or story file that does not
  /// exist (kNotFound); and when reading or writing the file fails (kIo).
  [[nodiscard]] Expected<SaveStoryResult> SaveStory(const SaveStoryParams& params) const;

  /// A live session of one story, drawn by this service's host adapter, for front ends that
  /// step it every frame with user input (the GUI). Fails like Render for an unknown story, a
  /// mode or background the host does not offer, or args that do not fit. The session borrows
  /// the adapter, so it must not outlive the service.
  [[nodiscard]] Expected<std::unique_ptr<harness::StorySession>> OpenSession(
      const SessionParams& params) const;

  /// Makes GetLogs read `store`, which the front end has installed as the global log sink.
  void UseLogStore(std::shared_ptr<const LogStore> store) noexcept { logs_ = std::move(store); }
  /// The most recent diagnostic messages; none when no log store is in use.
  [[nodiscard]] LogsResult GetLogs(const LogsQuery& query) const;

  /// The values the host adapter supports on each mode axis, asked of it once, when the
  /// service is made: front ends read them every frame.
  [[nodiscard]] const ModeSpace& Modes() const noexcept { return modes_; }
  [[nodiscard]] const ProjectConfig& Config() const noexcept { return config_; }
  [[nodiscard]] const Registry& Stories() const noexcept { return *registry_; }

 private:
  const Registry* registry_;              // never null
  std::unique_ptr<HostAdapter> adapter_;  // never null
  ModeSpace modes_;                       // adapter_'s
  ProjectConfig config_;
  std::shared_ptr<const LogStore> logs_;
};

}  // namespace dsb::services
