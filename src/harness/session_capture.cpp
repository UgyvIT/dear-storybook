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
  image_ = Image(static_cast<int>(std::lround(view.DisplaySize.x * density)),
                 static_cast<int>(std::lround(view.DisplaySize.y * density)), background);
  renderer.Render(view, image_, &stats_);
  if (transparent) {
    Unpremultiply(image_);  // blending onto transparent black leaves premultiplied colour
  }
  std::swap(key_, next_key_);
  version_ = NextCaptureVersion();
}

void SessionCapture::Forget() {
  image_ = {};
  key_.Clear();
  stats_ = {};
}

}  // namespace dsb::harness
