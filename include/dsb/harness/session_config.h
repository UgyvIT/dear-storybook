#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "dsb/base/random.h"
#include "dsb/core/forced_state.h"
#include "dsb/core/mode.h"

namespace dsb {
class HostAdapter;
}

namespace dsb::harness {

/// The padding around a story, in logical pixels, when neither the session nor the story's
/// decorators set one.
inline constexpr float kDefaultPadding = 16.0F;

/// How a StorySession draws its story. Sizes are logical pixels; the mode's scale turns them
/// into canvas pixels.
struct SessionConfig {
  Mode mode{};
  /// The host's look. Null uses DefaultHostAdapter. Must outlive the session.
  HostAdapter* adapter = nullptr;
  /// A ModeSpace background zone. Empty: the story's decorator, else "surface".
  std::string background{};
  /// Space around the story. Unset: the story's decorator, else kDefaultPadding.
  std::optional<float> padding{};
  /// States the story reads through Ctx::Forced().
  ForcedState forced{};
  /// The largest canvas an auto viewport may grow to.
  int max_canvas_width = 1280;
  int max_canvas_height = 800;
  /// Seeds Ctx::Rng() whenever the story (re)starts.
  std::uint64_t seed = Random::kDefaultSeed;
  /// Redraws only the part of a capture that changed (ADR 0005). False rasterizes every changed
  /// frame whole: the same pixels, for tests that check exactly that.
  bool incremental_capture = true;
};

/// How a story is stepped before it is captured (StorySession::Settle, RenderStory).
struct RenderOptions {
  /// Frames to run; fewer than 2 run 2, because an auto-sized window measures itself, hidden,
  /// in its first.
  int warmup_frames = 3;
  /// Runs one frame with a 10 s time step, so time-based animations reach their end state: the
  /// third from the end, but never the first, which starts what a story times from its first
  /// frame. With a forced hover or press it comes after the press has begun, and two frames
  /// follow it, which ImGui needs to open a tooltip whose delay it unlocks (a new tooltip
  /// measures itself hidden); more frames run if need be.
  bool settle_animations = true;
  float delta_time = 1.0F / 60.0F;
};

}  // namespace dsb::harness
