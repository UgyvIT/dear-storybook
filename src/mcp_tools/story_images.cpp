#include "story_images.h"

#include <cstdint>
#include <format>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/image/png.h"

namespace dsb::mcp_tools {
namespace {

constexpr std::string_view kPng = "image/png";

}  // namespace

std::vector<mcp::Resource> StoryImageResources(const services::WorkbenchService& service) {
  std::map<std::string, std::string, std::less<>> titles;
  for (const services::ComponentSummary& component : service.ListComponents({}).components) {
    titles.emplace(component.id, component.title);
  }
  const services::ListStoriesResult stories = service.ListStories({});
  std::vector<mcp::Resource> resources;
  resources.reserve(stories.stories.size());
  for (const services::StorySummary& story : stories.stories) {
    const auto title = titles.find(story.component);
    const std::string path =
        std::format("{}/{}", title == titles.end() ? story.component : title->second, story.name);
    resources.push_back({.uri = std::format("dsb://stories/{}/image.png", story.id),
                         .name = std::format("stories/{}/image.png", story.id),
                         .title = path,
                         .description = std::format("{} drawn in the default mode", path),
                         .mime_type = std::string(kPng)});
  }
  return resources;
}

mcp::ResourceTemplate StoryImageTemplate() {
  return {.uri_template = std::string(kStoryImageTemplate),
          .name = "story-image",
          .title = "Story image",
          .description =
              "A story drawn in the default mode, as a PNG; id from list_stories. "
              "render draws it in other modes and with other args",
          .mime_type = std::string(kPng)};
}

Expected<mcp::ResourceContents> DrawStoryImage(const services::WorkbenchService& service,
                                               std::string_view uri, std::string_view id) {
  const Expected<services::RenderResult> rendered = service.Render(
      {.story = std::string(id), .max_image_side = service.Config().mcp_image_max_side});
  if (!rendered) {
    return Unexpected(rendered.error());
  }
  if (rendered->image.Empty()) {
    return Unexpected(Error{.code = ErrorCode::kFailedPrecondition,
                            .message = std::format("The story '{}' drew nothing", id)});
  }
  Expected<std::vector<std::uint8_t>> png = EncodePng(rendered->image);
  if (!png) {
    return Unexpected(std::move(png).error());
  }
  return mcp::ResourceContents::Binary(std::string(uri), std::string(kPng), std::move(png).value());
}

}  // namespace dsb::mcp_tools
