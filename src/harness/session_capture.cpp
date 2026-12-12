#include "session_capture.h"

#include <cmath>
#include <utility>

#include <imgui.h>

#include "dsb/image/ops.h"

namespace dsb::harness {

void SessionCapture::Update(render::SoftwareRenderer& renderer, const ImDrawData& view,
                            Rgba8 background, bool transparent) {
  next_key_.Assign(view, background, transparent, renderer.TextureGeneration());
  if (next_key_ == key_) {
    return;  // the same picture as before
  }
  // The frame's pixel density: the renderer maps positions through FramebufferScale.
  const float density = view.FramebufferScale.x;
  const Frame frame{
      .bounds = {.x = 0,
                 .y = 0,
                 .width = static_cast<int>(std::lround(view.DisplaySize.x * density)),
                 .height = static_cast<int>(std::lround(view.DisplaySize.y * density))},
      .background = background,
      .transparent = transparent,
      .texture_generation = renderer.TextureGeneration(),
      .display_x = view.DisplayPos.x,
      .display_y = view.DisplayPos.y,
      .scale_x = view.FramebufferScale.x,
      .scale_y = view.FramebufferScale.y};
  Redraw(renderer, view, frame);
  std::swap(key_, next_key_);
}

void SessionCapture::Redraw(render::SoftwareRenderer& renderer, const ImDrawData& view,
                            const Frame& frame) {
  // A transparent picture is always drawn whole (below): no log to compare with.
  if (incremental_ && !frame.transparent) {
    next_log_.Assign(view, frame.bounds);
  } else {
    next_log_.Clear();
  }
  // A transparent picture is unpremultiplied after drawing, so it cannot be drawn over again.
  const bool partial = incremental_ && !frame.transparent && frame == frame_ && !image_.Empty();
  if (partial) {
    const Rect damage = log_.DamageTo(next_log_);
    std::swap(log_, next_log_);
    if (damage.Empty()) {
      return;  // other draw commands, the same pixels: the picture and its version stay
    }
    Fill(image_, damage, frame.background);
    renderer.RenderWithin(view, image_, damage, &stats_);
    change_ = {.since = version_, .rect = damage};
    version_ = NextCaptureVersion();
    return;
  }
  image_ = Image(frame.bounds.width, frame.bounds.height, frame.background);
  renderer.Render(view, image_, &stats_);
  if (frame.transparent) {
    Unpremultiply(image_);  // blending onto transparent black leaves premultiplied colour
  }
  std::swap(log_, next_log_);
  frame_ = frame;
  version_ = NextCaptureVersion();
  change_ = {.since = 0, .rect = image_.Bounds()};
}

void SessionCapture::Forget() {
  image_ = {};
  key_.Clear();
  log_.Clear();
  frame_ = {};
  stats_ = {};
  change_ = {};
}

}  // namespace dsb::harness
