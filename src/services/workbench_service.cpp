#include "dsb/services/workbench_service.h"

#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/harness/default_host_adapter.h"
#include "dsb/services/conventions.h"
#include "dsb/services/docs_markdown.h"

#include "baseline_service.h"
#include "diff_service.h"
#include "list_service.h"
#include "lookup.h"
#include "matrix_service.h"
#include "render_service.h"
#include "save_story_service.h"
#include "session_service.h"
#include "story_info_service.h"
#include "test_service.h"

namespace dsb::services {

WorkbenchService::WorkbenchService(const Registry& registry, std::unique_ptr<HostAdapter> adapter,
                                   ProjectConfig config)
    : registry_(&registry),
      adapter_(adapter ? std::move(adapter) : std::make_unique<harness::DefaultHostAdapter>()),
      config_(std::move(config)) {}

WorkbenchService::~WorkbenchService() = default;

ListComponentsResult WorkbenchService::ListComponents(const ListFilter& filter) const {
  return services::ListComponents(*registry_, filter);
}

ListStoriesResult WorkbenchService::ListStories(const ListFilter& filter) const {
  return services::ListStories(*registry_, filter);
}

Expected<StoryInfo> WorkbenchService::GetStory(std::string_view story_id) const {
  return GetStoryInfo(*registry_, story_id, config_.default_modes);
}

Expected<Json> WorkbenchService::Schema(std::string_view component_or_story_id) const {
  return ArgsSchema(*registry_, component_or_story_id);
}

Expected<std::string> WorkbenchService::ComponentDocs(std::string_view component_id) const {
  const Expected<const ComponentEntry*> component = FindComponent(*registry_, component_id);
  if (!component) {
    return Unexpected(component.error());
  }
  return ComponentDocsMarkdown(**component);
}

std::string WorkbenchService::Conventions() const {
  return ConventionsMarkdown(config_.conventions_file);
}

Expected<RenderResult> WorkbenchService::Render(const RenderParams& params) const {
  return RenderOne(*registry_, *adapter_, params);
}

Expected<MatrixResult> WorkbenchService::RenderMatrix(const MatrixParams& params) const {
  return RenderModeMatrix(*registry_, *adapter_, config_.default_modes, params);
}

Expected<snapshot::TestRunResult> WorkbenchService::RunTests(const TestParams& params,
                                                             const TestProgress& progress) const {
  return RunStoryTests({.registry = registry_, .adapter = adapter_.get(), .config = &config_},
                       params, progress);
}

Expected<DiffReport> WorkbenchService::Diff(const DiffParams& params) const {
  return DiffWithBaseline({.registry = registry_, .adapter = adapter_.get(), .config = &config_},
                          params);
}

Expected<BaselineResult> WorkbenchService::AcceptBaseline(
    const AcceptBaselineParams& params) const {
  return AcceptStoryBaseline({.registry = registry_, .adapter = adapter_.get(), .config = &config_},
                             params);
}

LogsResult WorkbenchService::GetLogs(const LogsQuery& query) const {
  return logs_ ? logs_->Recent(query) : LogsResult{};
}

Expected<SaveStoryResult> WorkbenchService::SaveStory(const SaveStoryParams& params) const {
  return SaveNewStory({.registry = registry_, .adapter = adapter_.get(), .config = &config_},
                      params);
}

Expected<std::unique_ptr<harness::StorySession>> WorkbenchService::OpenSession(
    const SessionParams& params) const {
  return OpenStorySession(*registry_, *adapter_, params);
}

ModeSpace WorkbenchService::Modes() const {
  return adapter_->Modes();
}

}  // namespace dsb::services
