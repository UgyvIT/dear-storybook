#pragma once

#include <optional>
#include <string>

namespace dsb {

/// How the canvas presents a story: the background zone behind it, the padding around it and
/// an optional fixed-width container (a card, a column). Unset fields inherit: story from
/// component, component from the session defaults.
struct Decorators {
  std::string background{};                ///< A ModeSpace background zone, e.g. "sunken".
  std::optional<float> padding{};          ///< Logical pixels around the story.
  std::optional<float> container_width{};  ///< Logical width the story is laid out in.

  bool operator==(const Decorators&) const = default;
};

/// `override`'s set fields replace `base`'s.
[[nodiscard]] Decorators MergeDecorators(const Decorators& base, const Decorators& override);

}  // namespace dsb
