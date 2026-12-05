#pragma once

#include <any>
#include <cstddef>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/error.h"
#include "dsb/base/expected.h"
#include "dsb/base/strings.h"
#include "dsb/base/type_name.h"
#include "dsb/core/budget.h"
#include "dsb/core/component_model.h"
#include "dsb/core/decorators.h"
#include "dsb/core/registry.h"
#include "dsb/core/snapshot_options.h"
#include "dsb/core/story.h"

namespace dsb {

template <class Props>
struct ExtraStories;

namespace detail {

/// The last member of every ExtraStories: adds the stories when the static object is
/// initialized. Non-copyable, like Registration, so the stories cannot be added twice.
template <class Props>
class ExtraStoriesRegistration {
 public:
  explicit ExtraStoriesRegistration(const ExtraStories<Props>& extra);
  ExtraStoriesRegistration(const ExtraStoriesRegistration&) = delete;
  ExtraStoriesRegistration& operator=(const ExtraStoriesRegistration&) = delete;
  ExtraStoriesRegistration(ExtraStoriesRegistration&&) = delete;
  ExtraStoriesRegistration& operator=(ExtraStoriesRegistration&&) = delete;
  ~ExtraStoriesRegistration() = default;
};

}  // namespace detail

/// More stories for a component declared earlier in the same file. Saved stories are written
/// this way, so that saving never rewrites the component's own declaration:
///
///     static const dsb::ExtraStories<StatusBadgeProps> kSavedStatusBadgeWaiting{
///         .component = "Display/Status badge",
///         .from = "Long text",
///         .stories = {{.name = "Waiting", .args = [](StatusBadgeProps& props) { ... }}},
///     };
///
/// The stories follow the component's own, in declaration order, and share its render
/// function and decorators. A story that leaves its render function, decorators, modes,
/// budget or snapshot settings at the default takes them from the `from` story; play scripts,
/// docs and args are never inherited, so the args describe the whole props.
///
/// Static objects are initialized in a defined order only within one file, so declare it after
/// the component, in the same file. A failure adds none of the stories and is recorded as a
/// registration error (see Registry::RegistrationErrors): an unknown component, Props other
/// than the component's, an unknown `from` story, a story without a name or with an id the
/// component already has.
template <class Props>
struct ExtraStories {
  std::string_view component{};  ///< The component's title or id.
  std::string_view from{};       ///< The name of the story to inherit from; empty: none.
  std::vector<Story<Props>> stories{};
  detail::ExtraStoriesRegistration<Props> registration{*this};  ///< Must stay the last member.
};

namespace detail {

/// The error for an ExtraStories naming no registered component.
[[nodiscard]] Error UnknownExtendedComponent(std::string_view component);
/// The error for an ExtraStories whose Props are not the component's.
[[nodiscard]] Error ExtendedPropsMismatch(const ComponentEntry& component,
                                          std::string_view props_type);
/// The error for a component without a typed model, which only a hand-built entry lacks.
[[nodiscard]] Error NotExtensible(const ComponentEntry& component);
/// The error for a `from` naming none of the component's stories, with the closest name.
[[nodiscard]] Error UnknownBaseStory(const ComponentEntry& component, std::string_view from);

/// `story`, with what it leaves at the default taken from `base`.
template <class Props>
[[nodiscard]] Story<Props> InheritFrom(Story<Props> story, const Story<Props>& base) {
  if (!story.render) {
    story.render = base.render;
  }
  if (story.decorators == Decorators{}) {
    story.decorators = base.decorators;
  }
  if (story.modes.empty()) {
    story.modes = base.modes;
  }
  if (story.budget == Budget{}) {
    story.budget = base.budget;
  }
  if (story.snapshot == SnapshotOptions{}) {
    story.snapshot = base.snapshot;
  }
  return story;
}

/// The story named `name` (surrounding whitespace ignored, as the registry trims names), or
/// null.
template <class Props>
[[nodiscard]] const Story<Props>* FindModelStory(const ComponentModel<Props>& model,
                                                 std::string_view name) {
  for (const Story<Props>& story : model.stories) {
    if (Trim(story.name) == Trim(name)) {
      return &story;
    }
  }
  return nullptr;
}

/// Adds the stories of `extra` to its component in `registry`: a new model with the stories
/// appended replaces the component's, so later additions build on these.
template <class Props>
[[nodiscard]] Expected<void> AddExtraStories(Registry& registry, const ExtraStories<Props>& extra) {
  using Model = ComponentModel<Props>;
  const ComponentEntry* component = registry.FindComponent(extra.component);
  if (component == nullptr) {
    return Unexpected(UnknownExtendedComponent(extra.component));
  }
  const auto* model = std::any_cast<std::shared_ptr<const Model>>(&component->model);
  if (model == nullptr && component->model.has_value()) {
    return Unexpected(ExtendedPropsMismatch(*component, TypeName<Props>()));
  }
  if (model == nullptr || *model == nullptr) {
    return Unexpected(NotExtensible(*component));
  }
  const Story<Props>* base = nullptr;
  if (!extra.from.empty()) {
    base = FindModelStory(**model, extra.from);
    if (base == nullptr) {
      return Unexpected(UnknownBaseStory(*component, extra.from));
    }
  }
  auto extended = std::make_shared<Model>(**model);
  const std::size_t first = extended->stories.size();
  extended->stories.reserve(first + extra.stories.size());
  for (const Story<Props>& story : extra.stories) {
    extended->stories.push_back(base == nullptr ? story : InheritFrom(story, *base));
  }
  const std::shared_ptr<const Model> shared = std::move(extended);
  std::vector<StoryEntry> entries;
  entries.reserve(extra.stories.size());
  for (std::size_t i = first; i < shared->stories.size(); ++i) {
    entries.push_back(MakeStoryEntry(shared, i));
  }
  return registry.AddStories(component->id, std::move(entries), shared);
}

template <class Props>
ExtraStoriesRegistration<Props>::ExtraStoriesRegistration(const ExtraStories<Props>& extra) {
  Registry& registry = RegistrationTarget();
  if (Expected<void> added = AddExtraStories(registry, extra); !added) {
    registry.RecordError(std::move(added).error());
  }
}

}  // namespace detail
}  // namespace dsb
