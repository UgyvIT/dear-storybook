#pragma once

// Results of the discovery services: listing components and stories, and describing one
// story. The CLI prints them, MCP returns them, the GUI reads them.

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/core/budget.h"
#include "dsb/core/snapshot_options.h"

namespace dsb::services {

/// Which components or stories a listing includes.
struct ListFilter {
  /// Comma-separated globs on ids and title paths ("Display/*,*--default"); empty: everything.
  std::string pattern{};

  bool operator==(const ListFilter&) const = default;
};

struct ComponentSummary {
  std::string id{};        ///< "display-status-badge".
  std::string title{};     ///< "Display/Status badge".
  std::string category{};  ///< "Display".
  std::string name{};      ///< "Status badge".
  std::string doc{};       ///< Markdown.
  int story_count = 0;

  bool operator==(const ComponentSummary&) const = default;
};

struct ListComponentsResult {
  std::vector<ComponentSummary> components{};  ///< Sorted by id.

  bool operator==(const ListComponentsResult&) const = default;
};

struct StorySummary {
  std::string id{};         ///< "display-status-badge--long-text".
  std::string component{};  ///< The component's id.
  std::string name{};       ///< "Long text".
  bool has_play = false;    ///< The story has an interaction script.

  bool operator==(const StorySummary&) const = default;
};

struct ListStoriesResult {
  std::vector<StorySummary> stories{};  ///< By component id, then in declaration order.

  bool operator==(const ListStoriesResult&) const = default;
};

/// Everything needed to work with one story without reading its source.
struct StoryInfo {
  StorySummary story{};
  std::string path{};  ///< "Display/Status badge/Long text".
  std::string doc{};   ///< The story's Markdown.
  ComponentSummary component{};
  /// JSON Schema of the args. Its defaults are this story's initial values: args are partial
  /// overrides of them.
  Json schema{};
  Json args{};            ///< The story's initial args, every field.
  Json overrides{};       ///< Only the fields the story changes from the props' defaults.
  std::string snippet{};  ///< The C++ call that draws the component with the story's args.
  std::vector<StorySummary> siblings{};  ///< The component's other stories.
  std::vector<std::string> modes{};      ///< Test modes: the story's own, else the project's.
  Budget budget{};
  SnapshotOptions snapshot{};
  bool has_custom_render = false;  ///< The story replaces the component's render function.

  bool operator==(const StoryInfo&) const = default;
};

}  // namespace dsb::services
