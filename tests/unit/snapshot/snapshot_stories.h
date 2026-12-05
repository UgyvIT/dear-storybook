#pragma once

#include <string_view>

#include "dsb/core/registry.h"

namespace dsb::testing {

/// A private registry with the stories the snapshot tests run. Their props are
/// {"text": "Snap", "lines": 1}. Registry order is the order below.
///
/// - snap-badge--default: the text in a framed button.
/// - snap-label--default: `lines` lines of `text`.
/// - snap-label--warning: logs a warning ("careful"), then draws.
/// - snap-label--unbalanced: leaves an ID pushed, an ImGui usage error ImGui recovers from.
/// - snap-label--throwing: throws std::runtime_error("broken").
/// - snap-label--blank: draws nothing.
/// - snap-label--skipped: its snapshot is skipped, reason "Animated".
/// - snap-label--tolerant: allows 40 differing pixels.
/// - snap-label--themed: names its own modes: "light".
/// - snap-label--misconfigured: names a theme no host offers: "sepia".
class SnapshotStories {
 public:
  SnapshotStories();

  /// The registry holding the stories.
  [[nodiscard]] const Registry& All() const noexcept { return registry_; }
  /// The story with `id`; throws std::out_of_range if there is none.
  [[nodiscard]] const StoryEntry& Story(std::string_view id) const;

 private:
  Registry registry_;
};

}  // namespace dsb::testing
