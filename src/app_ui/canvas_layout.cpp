#include "canvas_layout.h"

#include <algorithm>
#include <cmath>

#include "dsb/harness/frame_input.h"

namespace dsb::app_ui {

float FitZoom(ImVec2 area, ImVec2 image, float margin) noexcept {
  if (image.x <= 0.0F || image.y <= 0.0F) {
    return 1.0F;
  }
  const float width = std::max(area.x - (2.0F * margin), 1.0F);
  const float height = std::max(area.y - (2.0F * margin), 1.0F);
  return std::clamp(std::min(width / image.x, height / image.y), kMinZoom, 1.0F);
}

CanvasLayout LayoutCanvas(const CanvasArea& area, ImVec2 image, const CanvasOptions& options,
                          float margin) {
  const float zoom = options.fit ? FitZoom(area.Size(), image, margin) : ClampZoom(options.zoom);
  const ImVec2 pan = options.fit ? ImVec2() : options.pan;
  const ImVec2 size(image.x * zoom, image.y * zoom);
  const ImVec2 centre = area.Centre();
  const ImVec2 origin(std::round(centre.x + pan.x - (size.x * 0.5F)),
                      std::round(centre.y + pan.y - (size.y * 0.5F)));
  return {.transform = {.origin = origin, .zoom = zoom}, .size = size};
}

std::optional<StoryPixel> StoryPixelAt(const CanvasLayout& layout, ImVec2 picture,
                                       ImVec2 point) noexcept {
  if (!layout.Contains(point) || picture.x < 1.0F || picture.y < 1.0F) {
    return std::nullopt;
  }
  const ImVec2 story = layout.transform.ToStory(point);
  // The far edge rounds into the last pixel rather than past it.
  return StoryPixel{
      .x = std::clamp(static_cast<int>(std::floor(story.x)), 0, static_cast<int>(picture.x) - 1),
      .y = std::clamp(static_cast<int>(std::floor(story.y)), 0, static_cast<int>(picture.y) - 1)};
}

float StoryPixelDensity(float zoom, float framebuffer_scale, ImVec2 picture) noexcept {
  float density = std::clamp(zoom * framebuffer_scale, 1.0F, harness::kMaxPixelDensity);
  const float pixels = picture.x * picture.y;
  if (pixels > 0.0F) {
    density = std::min(density, std::sqrt(kMaxStoryPixels / pixels));
  }
  return std::max(density, 1.0F);
}

void ZoomAt(CanvasOptions& options, const CanvasArea& area, const CanvasLayout& layout,
            ImVec2 cursor, float zoom) {
  const float next = ClampZoom(zoom);
  const ImVec2 story = layout.transform.ToStory(cursor);
  const float scale = next / layout.transform.zoom;
  const ImVec2 size(layout.size.x * scale, layout.size.y * scale);
  const ImVec2 origin(cursor.x - (story.x * next), cursor.y - (story.y * next));
  const ImVec2 centre = area.Centre();
  options.fit = false;
  options.zoom = next;
  options.pan =
      ImVec2(origin.x + (size.x * 0.5F) - centre.x, origin.y + (size.y * 0.5F) - centre.y);
}

}  // namespace dsb::app_ui
