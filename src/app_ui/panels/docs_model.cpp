#include "panels/docs_model.h"

#include <string_view>
#include <utility>
#include <vector>

namespace dsb::app_ui {
namespace {

std::vector<GalleryStory> ComponentStories(const Registry& registry, std::string_view story_id) {
  std::vector<GalleryStory> stories;
  const StoryEntry* story = registry.FindStory(story_id);
  if (story == nullptr || story->component == nullptr) {
    return stories;
  }
  stories.reserve(story->component->stories.size());
  for (const StoryEntry& entry : story->component->stories) {
    stories.push_back({.id = entry.id, .name = entry.name});
  }
  return stories;
}

}  // namespace

void DocsModel::Show(const services::WorkbenchService& service, std::string_view story_id) {
  if (story_id == story_id_ && (page_ || failure_ || story_id.empty())) {
    return;
  }
  story_id_ = std::string(story_id);
  page_.reset();
  failure_.reset();
  if (story_id_.empty()) {
    return;
  }
  ++loads_;
  Expected<services::StoryInfo> info = service.GetStory(story_id_);
  if (!info) {
    failure_ = std::move(info).error();
    return;
  }
  DocsPage page{.info = std::move(*info)};
  // The component's schema has the props' defaults; the story's has its own values. Should it
  // fail, the story's schema still names every prop.
  const Expected<Json> schema = service.Schema(page.info.component.id);
  page.props = BuildPropRows(schema ? *schema : page.info.schema);
  page.stories = ComponentStories(service.Stories(), story_id_);
  page_ = std::move(page);
}

}  // namespace dsb::app_ui
