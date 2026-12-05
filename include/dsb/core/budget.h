#pragma once

#include <optional>

namespace dsb {

/// Performance limits for one story, checked by the test runner. Unset limits are not checked.
struct Budget {
  std::optional<double> max_render_ms{};  ///< Median CPU time of the story's render function.
  std::optional<int> max_vertices{};
  std::optional<int> max_draw_commands{};

  [[nodiscard]] bool Empty() const noexcept {
    return !max_render_ms && !max_vertices && !max_draw_commands;
  }
  bool operator==(const Budget&) const = default;
};

}  // namespace dsb
