#pragma once

#include <any>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/error.h"
#include "dsb/base/expected.h"
#include "dsb/core/args_instance.h"
#include "dsb/core/budget.h"
#include "dsb/core/decorators.h"
#include "dsb/core/forced_state.h"
#include "dsb/core/play.h"
#include "dsb/core/snapshot_options.h"

namespace dsb {

struct ComponentEntry;

/// A registered story, independent of its props type.
struct StoryEntry {
  std::string id{};    ///< "display-status-badge--long-text", set by the registry.
  std::string name{};  ///< "Long text".
  std::string doc{};
  const ComponentEntry* component = nullptr;  ///< Set by the registry; stable.
  /// Mode matrix expressions ("dark;light,phone") replacing the default test modes.
  std::vector<std::string> modes{};
  Budget budget{};
  Decorators decorators{};  ///< Component decorators with the story's applied on top.
  SnapshotOptions snapshot{};
  bool has_custom_render = false;
  std::function<void(Play&)> play{};
  std::function<std::unique_ptr<ArgsInstance>()> make_args{};
  ForcedState forced{};  ///< Initial state when the session supplies no forced flags.

  /// "Display/Status badge/Long text": what title globs match.
  [[nodiscard]] std::string Path() const;
};

/// A registered component with its stories in declaration order.
struct ComponentEntry {
  std::string id{};        ///< "display-status-badge", set by the registry.
  std::string title{};     ///< "Display/Status badge".
  std::string category{};  ///< "Display" (everything before the last '/'; may be empty).
  std::string name{};      ///< "Status badge".
  std::string function{};  ///< The component function for code snippets.
  std::string doc{};       ///< Markdown.
  std::string props_type{};
  bool has_render = false;  ///< The component has a render function for its stories.
  /// The file declaring the component, as the compiler spelled it (usually absolute); empty
  /// when unknown, as for hand-built entries.
  std::string source_file{};
  std::vector<StoryEntry> stories{};
  /// The typed model the stories share, a std::shared_ptr<const
  /// detail::ComponentModel<Props>>, which ExtraStories extends; empty for hand-built entries.
  std::any model{};
};

/// All registered components, sorted by id. Story files register into Registry::Global()
/// during static initialization; failures are kept as RegistrationErrors because nothing can
/// report them at that point.
class Registry {
 public:
  static Registry& Global();

  /// Validates the entry (non-empty title, stories with names, unique ids), assigns ids and
  /// back-pointers, and inserts it in order.
  [[nodiscard]] Expected<void> Add(ComponentEntry entry);
  /// Appends stories to the component with the id or exact title `id_or_title`, validated as
  /// Add validates a component's: each needs a name and something to draw, and an id the
  /// component does not have yet. All of them are added, in order, or none. `model` then
  /// replaces the component's model (see ComponentEntry::model).
  ///
  /// Fails with kInvalidArgument, the component's title as context, for an unknown component,
  /// no stories and an invalid story; the component keeps its stories and model. Meant for
  /// registration time, like Add: pointers to the component's stories found earlier are
  /// invalidated.
  [[nodiscard]] Expected<void> AddStories(std::string_view id_or_title,
                                          std::vector<StoryEntry> stories, std::any model);
  void RecordError(Error error);

  [[nodiscard]] std::vector<const ComponentEntry*> Components() const;
  /// By id ("display-status-badge") or exact title ("Display/Status badge").
  [[nodiscard]] const ComponentEntry* FindComponent(std::string_view id_or_title) const;
  [[nodiscard]] const StoryEntry* FindStory(std::string_view story_id) const;
  /// Stories whose id or path ("Display/Status badge/Long text") matches any of the
  /// comma-separated globs; an empty pattern matches all. Registry order.
  [[nodiscard]] std::vector<const StoryEntry*> MatchStories(std::string_view globs) const;
  [[nodiscard]] std::size_t StoryCount() const noexcept;
  [[nodiscard]] std::span<const Error> RegistrationErrors() const noexcept { return errors_; }

 private:
  std::vector<std::unique_ptr<ComponentEntry>> components_;  // unique_ptr: stable addresses
  std::vector<Error> errors_;
};

/// The registry component registrations go to: Registry::Global(), unless a
/// ScopedRegistrationTarget redirects it (tests, tools building private registries).
[[nodiscard]] Registry& RegistrationTarget();

class ScopedRegistrationTarget {
 public:
  explicit ScopedRegistrationTarget(Registry& target);
  ScopedRegistrationTarget(const ScopedRegistrationTarget&) = delete;
  ScopedRegistrationTarget& operator=(const ScopedRegistrationTarget&) = delete;
  ScopedRegistrationTarget(ScopedRegistrationTarget&&) = delete;
  ScopedRegistrationTarget& operator=(ScopedRegistrationTarget&&) = delete;
  ~ScopedRegistrationTarget();

 private:
  Registry* previous_;
};

/// Adds the entry to RegistrationTarget(), recording the error there if it is rejected.
void RegisterComponent(ComponentEntry entry);

}  // namespace dsb
