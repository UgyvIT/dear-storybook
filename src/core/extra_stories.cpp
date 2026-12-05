#include "dsb/core/extra_stories.h"

#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/suggest.h"

namespace dsb::detail {

Error UnknownExtendedComponent(std::string_view component) {
  return Error{.code = ErrorCode::kInvalidArgument,
               .message = std::format("ExtraStories names the unknown component '{}'; declare "
                                      "ExtraStories after the component, in the same file",
                                      component),
               .context = std::string(component)};
}

Error ExtendedPropsMismatch(const ComponentEntry& component, std::string_view props_type) {
  return Error{.code = ErrorCode::kInvalidArgument,
               .message = std::format("ExtraStories<{}> cannot extend '{}', whose props are {}",
                                      props_type, component.title, component.props_type),
               .context = component.title};
}

Error NotExtensible(const ComponentEntry& component) {
  return Error{.code = ErrorCode::kInvalidArgument,
               .message = std::format("'{}' has no story model to extend; ExtraStories extends "
                                      "only components declared with dsb::Component",
                                      component.title),
               .context = component.title};
}

Error UnknownBaseStory(const ComponentEntry& component, std::string_view from) {
  std::vector<std::string_view> names;
  names.reserve(component.stories.size());
  for (const StoryEntry& story : component.stories) {
    names.emplace_back(story.name);
  }
  std::string message = std::format("ExtraStories for '{}' inherits from the unknown story '{}'",
                                    component.title, from);
  if (const auto closest = SuggestClosest(from, names)) {
    message += std::format("; did you mean '{}'?", *closest);
  }
  return Error{.code = ErrorCode::kInvalidArgument,
               .message = std::move(message),
               .context = component.title};
}

}  // namespace dsb::detail
