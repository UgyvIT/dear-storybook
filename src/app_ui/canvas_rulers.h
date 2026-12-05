#pragma once

#include <vector>

namespace dsb::app_ui {

/// How a ruler is divided at a zoom, in story pixels: a short tick every `minor`, a long,
/// labelled one every `major`.
struct RulerScale {
  int minor = 10;
  int major = 50;
  bool operator==(const RulerScale&) const = default;
};

/// The finest division whose labels stay at least `min_label_gap` screen pixels apart (from
/// 10, 20, 50, 100, ... story pixels) and whose short ticks at least `min_tick_gap`.
[[nodiscard]] RulerScale ChooseRulerScale(float zoom, float min_label_gap, float min_tick_gap);

/// One tick of a ruler: where it is on screen and the story pixel it marks.
struct RulerTick {
  float screen = 0.0F;
  int value = 0;
  bool major = false;
  bool operator==(const RulerTick&) const = default;
};

/// The ticks between the screen coordinates `from` and `to` of a ruler whose story pixel 0 is
/// at screen `origin`, `zoom` screen pixels per story pixel apart.
[[nodiscard]] std::vector<RulerTick> RulerTicks(float origin, float zoom, float from, float to,
                                                const RulerScale& scale);

}  // namespace dsb::app_ui
