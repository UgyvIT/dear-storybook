#include "dsb/services/workbench_service.h"

#include <utility>

#include "dsb/harness/default_host_adapter.h"

#include "list_service.h"
#include "story_info_service.h"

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

ModeSpace WorkbenchService::Modes() const {
  return adapter_->Modes();
}

}  // namespace dsb::services
