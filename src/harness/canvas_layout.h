#pragma once

#include <optional>
#include <string>

#include "dsb/core/decorators.h"
#include "dsb/harness/session_config.h"

namespace dsb::harness {

/// Where and how big a session draws its story, in canvas pixels (logical pixels times the
/// mode's scale), with the session's settings layered over the story's decorators.
struct CanvasLayout {
  bool auto_size = true;  ///< The story window fits its content; the capture is cropped.
  int width = 0;          ///< The canvas, which is ImGui's display size.
  int height = 0;
  float scale = 1.0F;
  float padding = 0.0F;
  std::optional<float> container_width{};  ///< A fixed width for the story window.
  std::string background{};                ///< The background zone.

  bool operator==(const CanvasLayout&) const = default;
};

/// The mode's scale as a factor, clamped to the supported range.
[[nodiscard]] float ModeScale(const Mode& mode) noexcept;

[[nodiscard]] CanvasLayout ResolveCanvasLayout(const SessionConfig& config,
                                               const Decorators& decorators);

}  // namespace dsb::harness
