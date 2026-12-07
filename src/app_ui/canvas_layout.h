#pragma once

#include <optional>

#include <imgui.h>

#include "app_state.h"
#include "canvas_input.h"

namespace dsb::app_ui {

/// The space the canvas panel has for the story image, in screen pixels.
struct CanvasArea {
  ImVec2 min{};
  ImVec2 max{};

  [[nodiscard]] ImVec2 Size() const noexcept { return {max.x - min.x, max.y - min.y}; }
  [[nodiscard]] ImVec2 Centre() const noexcept {
    return {(min.x + max.x) * 0.5F, (min.y + max.y) * 0.5F};
  }
};

/// Where the image goes: its transform (origin and zoom) and its size on screen.
struct CanvasLayout {
  CanvasTransform transform{};
  ImVec2 size{};  ///< The image on screen.
  /// The image size, in canvas pixels, that was placed: centred, and fitted with the fit on.
  ImVec2 placed{};

  [[nodiscard]] ImVec2 Max() const noexcept {
    return {transform.origin.x + size.x, transform.origin.y + size.y};
  }
  [[nodiscard]] bool Contains(ImVec2 point) const noexcept {
    return point.x >= transform.origin.x && point.y >= transform.origin.y && point.x < Max().x
           && point.y < Max().y;
  }
};

/// The space kept free around a fitted image, in unscaled pixels: room for the caption chip,
/// the shadow and the rulers.
inline constexpr float kFitMargin = 40.0F;

/// The zoom that shows all of an `image` inside `area` with `margin` on every side, never
/// above 100% (a small component stays crisp at its real size) and never below kMinZoom.
[[nodiscard]] float FitZoom(ImVec2 area, ImVec2 image, float margin) noexcept;

/// Places an `image` in `area`: fitted, or at the options' zoom moved by their pan, centred
/// either way, the origin on a whole pixel so 100% stays sharp.
[[nodiscard]] CanvasLayout LayoutCanvas(const CanvasArea& area, ImVec2 image,
                                        const CanvasOptions& options, float margin);

/// A pixel of the story's picture.
struct StoryPixel {
  int x = 0;
  int y = 0;
  bool operator==(const StoryPixel&) const = default;
};

/// The pixel of a `picture` (in canvas pixels) laid out as `layout` under the screen `point`;
/// none outside the picture.
[[nodiscard]] std::optional<StoryPixel> StoryPixelAt(const CanvasLayout& layout, ImVec2 picture,
                                                     ImVec2 point) noexcept;

/// The most pixels a story is rendered with: zooming a large viewport in stops sharpening
/// before the software renderer would spend a frame's budget on it.
inline constexpr float kMaxStoryPixels = 8'000'000.0F;

/// The pixel density to render a `picture` (in canvas pixels) at, so that it stays sharp at
/// `zoom` on a display with `framebuffer_scale`: one image pixel per screen pixel, between 1
/// and harness::kMaxPixelDensity, and within kMaxStoryPixels.
[[nodiscard]] float StoryPixelDensity(float zoom, float framebuffer_scale, ImVec2 picture) noexcept;

/// Zooms to `zoom` keeping the story pixel under `cursor` where it is, as a pointer zoom
/// should: updates `options` (zoom and pan; fit off) from the current `layout`, for the next
/// LayoutCanvas of the image it placed.
void ZoomAt(CanvasOptions& options, const CanvasArea& area, const CanvasLayout& layout,
            ImVec2 cursor, float zoom);

}  // namespace dsb::app_ui
