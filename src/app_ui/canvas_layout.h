#pragma once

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

/// Zooms to `zoom` keeping the story pixel under `cursor` where it is, as a pointer zoom
/// should: updates `options` (zoom and pan; fit off) from the current `layout`.
void ZoomAt(CanvasOptions& options, const CanvasArea& area, const CanvasLayout& layout,
            ImVec2 cursor, float zoom);

}  // namespace dsb::app_ui
