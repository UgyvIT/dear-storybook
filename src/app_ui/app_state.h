#pragma once

// What the workbench is showing right now, as plain data. Panels read and write it, settings
// persist part of it, and tests build it by hand: keeping behaviour out of it lets each of
// those happen without a window or a running story.

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "dsb/core/forced_state.h"
#include "dsb/core/mode.h"
#include "dsb/core/registry.h"
#include "dsb/image/image.h"

#include "layout_class.h"
#include "theme/tokens.h"
#include "touch/pinch.h"
#include "ui_scale.h"

namespace dsb::app_ui {

/// How the canvas presents the story image. Separate from the story's mode: zooming or
/// toggling the grid changes the view of the pixels, never the pixels themselves.
struct CanvasOptions {
  float zoom = 1.0F;  ///< Screen pixels per story pixel, used while `fit` is off.
  bool fit = true;    ///< Scales the image to the canvas, ignoring `zoom` and `pan`.
  bool rulers = true;
  bool grid = false;
  bool frame = true;  ///< The outline and shadow that separate the story from the surround.
  ImVec2 pan{};       ///< Offset of the image centre from the canvas centre, in screen pixels.
  std::string background = "surface";  ///< A ModeSpace::backgrounds name.

  /// Memberwise; ImVec2 has no operator== of its own.
  [[nodiscard]] bool operator==(const CanvasOptions& other) const;
};

/// The most recently opened stories remembered; older ones fall off the end.
inline constexpr std::size_t kMaxRecents = 10;

/// A story pixel and its colour, as the canvas found it under the pointer.
struct CanvasProbe {
  int x = 0;  ///< In story pixels from the image's top-left corner.
  int y = 0;
  Rgba8 color{};
  bool operator==(const CanvasProbe&) const = default;
};

/// The state of the workbench shared by its panels.
struct AppState {
  std::string selected_story_id{};
  Mode mode{};  ///< The story's mode, not the chrome's.
  ForcedState forced{};
  CanvasOptions canvas{};
  ChromeTheme chrome_theme = ChromeTheme::kDark;  ///< The workbench's own look.
  int ui_scale_percent = kDefaultUiScale;         ///< The interface's size; see ui_scale.h.
  std::string search{};
  std::vector<std::string> favourites{};  ///< Story ids, in the order they were added.
  std::vector<std::string> recents{};     ///< Story ids, newest first, at most kMaxRecents.
  /// The canvas forwards keyboard and mouse to the story, so workbench shortcuts that would
  /// steal the story's keys stay quiet.
  bool canvas_has_input = false;
  /// The pointer is over the story's picture in this frame: the canvas sets it when it draws, the
  /// workbench clears it before. The story's cursor shows only then; not saved.
  bool over_story = false;
  /// The story pixel under the pointer while it is over the story, for the status bar; not
  /// saved.
  std::optional<CanvasProbe> probe{};
  /// How the panels are arranged this frame, from the window's size and `touch`; not saved.
  LayoutClass layout = LayoutClass::kDesktop;
  /// The panel (its Id) the compact layout shows.
  std::string compact_view = "canvas";
  /// The workbench is sized for a finger: one has been used, and no mouse since.
  bool touch = false;
  /// What two fingers did this frame, for the canvas to zoom and pan; not saved.
  std::optional<PinchStep> pinch{};
};

/// Moves `story_id` to the front of the recents, dropping an older entry for it and the
/// oldest entry beyond kMaxRecents. An empty id is ignored.
void AddRecent(AppState& state, std::string_view story_id);

/// Adds `story_id` to the end of the favourites, or removes it. Returns whether it is a
/// favourite now. An empty id is ignored and is never a favourite.
bool ToggleFavourite(AppState& state, std::string_view story_id);

[[nodiscard]] bool IsFavourite(const AppState& state, std::string_view story_id);

/// Drops favourites, recents and the selection that name stories `registry` no longer has,
/// after a rebuild renamed or removed them, so no panel offers a story that cannot open.
void ForgetMissingStories(AppState& state, const Registry& registry);

/// The zoom range of the canvas: below 25 % a story is unreadable, above 800 % one story pixel
/// already fills a large key cap.
inline constexpr float kMinZoom = 0.25F;
inline constexpr float kMaxZoom = 8.0F;

/// The zoom levels the zoom buttons and shortcuts step through, ascending: 25, 33, 50, 67, 75,
/// 100, 125, 150, 200, 300, 400, 600 and 800 %. Fixed stops keep the image on simple pixel
/// ratios, where nearest-neighbour sampling looks even.
[[nodiscard]] std::span<const float> ZoomStops() noexcept;

/// The next stop above `zoom`; from between two stops, the upper one. kMaxZoom at the top.
[[nodiscard]] float ZoomIn(float zoom) noexcept;

/// The next stop below `zoom`; from between two stops, the lower one. kMinZoom at the bottom.
[[nodiscard]] float ZoomOut(float zoom) noexcept;

/// `zoom` limited to [kMinZoom, kMaxZoom]; 1 for NaN, so a corrupt value cannot hide the image.
[[nodiscard]] float ClampZoom(float zoom) noexcept;

}  // namespace dsb::app_ui
