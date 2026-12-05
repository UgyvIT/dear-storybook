#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <source_location>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "dsb/base/type_name.h"
#include "dsb/core/component_model.h"
#include "dsb/core/ctx.h"
#include "dsb/core/decorators.h"
#include "dsb/core/registry.h"
#include "dsb/core/story.h"
#include "dsb/describe/cpp_snippet.h"
#include "dsb/describe/type_traits.h"

namespace dsb {

template <class Props>
struct Component;

namespace detail {

/// The last member of every Component: registers the component when the static object is
/// initialized. Non-copyable, so a Component cannot be copied by accident (a copy would
/// register twice).
template <class Props>
class Registration {
 public:
  explicit Registration(const Component<Props>& component);
  Registration(const Registration&) = delete;
  Registration& operator=(const Registration&) = delete;
  Registration(Registration&&) = delete;
  Registration& operator=(Registration&&) = delete;
  ~Registration() = default;
};

}  // namespace detail

/// A component and its stories, written as a static object in a .stories.cpp file:
///
///     static dsb::Component<StatusBadgeProps> kStatusBadge{
///         .title = "Display/Status badge",
///         .render = [](StatusBadgeProps& p, dsb::Ctx& ctx) {
///           if (StatusBadge("##badge", p).clicked) ctx.Action("clicked");
///         },
///         .stories = {{.name = "Default"},
///                     {.name = "Warning", .args = [](StatusBadgeProps& a) { ... }}},
///     };
///
/// The render function receives the live props, so it can write controlled state back
/// (p.checked = !p.checked) and the controls follow; copy the props first when drawing
/// several variants. A component without stories gets an implicit "Default" story.
template <class Props>
struct Component {
  static_assert(describe::HasDescribe<Props>,
                "Props needs a Describe(Props&, V&) function found by argument-dependent lookup");
  static_assert(std::is_default_constructible_v<Props> && std::is_copy_constructible_v<Props>,
                "Props must be default-constructible and copyable");

  std::string_view title{};     ///< "Display/Status badge": category path and name.
  std::string_view doc{};       ///< Markdown.
  std::string_view function{};  ///< For code snippets; default: Props type name minus "Props".
  std::function<void(Props&, Ctx&)> render{};
  std::vector<Story<Props>> stories{};
  Decorators decorators{};
  /// Where the component is declared. Never set it: as a default member initializer it is
  /// evaluated at the aggregate initialization, so it names the story file, which is where
  /// saved stories are appended.
  std::source_location source = std::source_location::current();
  detail::Registration<Props> registration{*this};  ///< Must stay the last member.
};

namespace detail {

/// The registry entry of a component: copies everything, so the Component object is not
/// referenced afterwards.
template <class Props>
[[nodiscard]] ComponentEntry MakeComponentEntry(const Component<Props>& component) {
  auto model = std::make_shared<ComponentModel<Props>>();
  model->render = component.render;
  model->stories = component.stories;
  if (model->stories.empty()) {
    model->stories.push_back(Story<Props>{.name = "Default"});
  }

  ComponentEntry entry;
  entry.title = std::string(component.title);
  entry.doc = std::string(component.doc);
  entry.props_type = std::string(TypeName<Props>());
  entry.function = component.function.empty() ? describe::DefaultFunctionName(entry.props_type)
                                              : std::string(component.function);
  entry.has_render = static_cast<bool>(component.render);
  entry.source_file = component.source.file_name();
  for (std::size_t i = 0; i < model->stories.size(); ++i) {
    const Story<Props>& story = model->stories[i];
    StoryEntry& added = entry.stories.emplace_back();
    added.name = std::string(story.name);
    added.doc = std::string(story.doc);
    added.modes.assign(story.modes.begin(), story.modes.end());
    added.budget = story.budget;
    added.decorators = MergeDecorators(component.decorators, story.decorators);
    added.snapshot = story.snapshot;
    added.has_custom_render = static_cast<bool>(story.render);
    added.play = story.play;
    added.make_args = [model, i] {
      return std::unique_ptr<ArgsInstance>(std::make_unique<StoryArgs<Props>>(model, i));
    };
  }
  return entry;
}

template <class Props>
Registration<Props>::Registration(const Component<Props>& component) {
  RegisterComponent(MakeComponentEntry(component));
}

}  // namespace detail
}  // namespace dsb
