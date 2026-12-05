#pragma once

#include <optional>

namespace dsb {

/// Performance limits for one story. get_story and the component docs report them; the test
/// runner does not check them yet (planned with the performance tools).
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
