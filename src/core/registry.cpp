#include "dsb/core/registry.h"

#include <algorithm>
#include <any>
#include <cstddef>
#include <format>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/glob.h"
#include "dsb/base/slug.h"
#include "dsb/base/strings.h"

namespace dsb {
namespace {

Registry*& TargetOverride() {
  static Registry* target = nullptr;
  return target;
}

Unexpected<Error> Invalid(std::string message, std::string_view title) {
  return MakeError(ErrorCode::kInvalidArgument, std::move(message), std::string(title));
}

// Validates the stories from `first` on and gives them ids, unique among all the entry's.
Expected<void> AssignStoryIds(ComponentEntry& entry, std::size_t first) {
  for (std::size_t i = first; i < entry.stories.size(); ++i) {
    StoryEntry& story = entry.stories[i];
    story.name = std::string(Trim(story.name));
    if (story.name.empty()) {
      return Invalid(std::format("Story {} of '{}' has no name", i + 1, entry.title), entry.title);
    }
    if (!story.make_args) {
      return Invalid(
          std::format("Story '{}' of '{}' cannot create its args", story.name, entry.title),
          entry.title);
    }
    if (!story.has_custom_render && !entry.has_render) {
      return Invalid(std::format("Story '{}' of '{}' has nothing to draw: give the component or "
                                 "the story a render function",
                                 story.name, entry.title),
                     entry.title);
    }
    story.id = MakeStoryId(entry.title, story.name);
    for (std::size_t j = 0; j < i; ++j) {
      if (entry.stories[j].id == story.id) {
        return Invalid(std::format("Stories '{}' and '{}' of '{}' have the same id '{}'",
                                   entry.stories[j].name, story.name, entry.title, story.id),
                       entry.title);
      }
    }
  }
  return {};
}

ComponentEntry* FindIn(const std::vector<std::unique_ptr<ComponentEntry>>& components,
                       std::string_view id_or_title) {
  const auto found = std::ranges::find_if(components, [id_or_title](const auto& component) {
    return component->id == id_or_title || component->title == id_or_title;
  });
  return found == components.end() ? nullptr : found->get();
}

}  // namespace

std::string StoryEntry::Path() const {
  return component == nullptr ? name : component->title + "/" + name;
}

Registry& Registry::Global() {
  static Registry registry;
  return registry;
}

Expected<void> Registry::Add(ComponentEntry entry) {
  entry.title = std::string(Trim(entry.title));
  if (entry.title.empty()) {
    return Invalid("A component needs a title such as \"Display/Status badge\"", "");
  }
  const std::size_t slash = entry.title.rfind('/');
  entry.category =
      slash == std::string::npos ? "" : std::string(Trim(entry.title.substr(0, slash)));
  entry.name =
      std::string(Trim(slash == std::string::npos ? entry.title : entry.title.substr(slash + 1)));
  if (entry.name.empty()) {
    return Invalid(
        std::format("The title '{}' has no component name after its last '/'", entry.title),
        entry.title);
  }
  if (entry.stories.empty()) {
    return Invalid(std::format("Component '{}' has no stories", entry.title), entry.title);
  }
  entry.id = MakeComponentId(entry.title);
  if (const ComponentEntry* existing = FindComponent(entry.id)) {
    return Invalid(std::format("Component '{}' has the id '{}' that '{}' already uses", entry.title,
                               entry.id, existing->title),
                   entry.title);
  }
  if (auto assigned = AssignStoryIds(entry, 0); !assigned) {
    return assigned;
  }

  auto owned = std::make_unique<ComponentEntry>(std::move(entry));
  for (StoryEntry& story : owned->stories) {
    story.component = owned.get();
  }
  const auto position = std::ranges::lower_bound(
      components_, owned->id, {}, [](const auto& component) { return component->id; });
  components_.insert(position, std::move(owned));
  return {};
}

Expected<void> Registry::AddStories(std::string_view id_or_title, std::vector<StoryEntry> stories,
                                    std::any model) {
  ComponentEntry* component = FindIn(components_, id_or_title);
  if (component == nullptr) {
    return Invalid(std::format("Cannot add stories to the unknown component '{}'", id_or_title),
                   id_or_title);
  }
  if (stories.empty()) {
    return Invalid(std::format("No stories to add to '{}'", component->title), component->title);
  }
  std::vector<StoryEntry>& all = component->stories;
  const std::size_t first = all.size();
  all.insert(all.end(), std::make_move_iterator(stories.begin()),
             std::make_move_iterator(stories.end()));
  if (auto assigned = AssignStoryIds(*component, first); !assigned) {
    all.erase(all.begin() + static_cast<std::ptrdiff_t>(first), all.end());
    return assigned;
  }
  for (std::size_t i = first; i < all.size(); ++i) {
    all[i].component = component;
  }
  component->model = std::move(model);
  return {};
}

void Registry::RecordError(Error error) {
  errors_.push_back(std::move(error));
}

std::vector<const ComponentEntry*> Registry::Components() const {
  std::vector<const ComponentEntry*> components;
  components.reserve(components_.size());
  for (const auto& component : components_) {
    components.push_back(component.get());
  }
  return components;
}

const ComponentEntry* Registry::FindComponent(std::string_view id_or_title) const {
  return FindIn(components_, id_or_title);
}

const StoryEntry* Registry::FindStory(std::string_view story_id) const {
  for (const auto& component : components_) {
    for (const StoryEntry& story : component->stories) {
      if (story.id == story_id) {
        return &story;
      }
    }
  }
  return nullptr;
}

std::vector<const StoryEntry*> Registry::MatchStories(std::string_view globs) const {
  std::vector<const StoryEntry*> matches;
  for (const auto& component : components_) {
    for (const StoryEntry& story : component->stories) {
      if (GlobMatchAny(globs, story.id) || GlobMatchAny(globs, story.Path())) {
        matches.push_back(&story);
      }
    }
  }
  return matches;
}

std::size_t Registry::StoryCount() const noexcept {
  std::size_t count = 0;
  for (const auto& component : components_) {
    count += component->stories.size();
  }
  return count;
}

Registry& RegistrationTarget() {
  Registry* target = TargetOverride();
  return target == nullptr ? Registry::Global() : *target;
}

ScopedRegistrationTarget::ScopedRegistrationTarget(Registry& target) : previous_(TargetOverride()) {
  TargetOverride() = &target;
}

ScopedRegistrationTarget::~ScopedRegistrationTarget() {
  TargetOverride() = previous_;
}

void RegisterComponent(ComponentEntry entry) {
  Registry& registry = RegistrationTarget();
  if (auto added = registry.Add(std::move(entry)); !added) {
    registry.RecordError(std::move(added).error());
  }
}

}  // namespace dsb
