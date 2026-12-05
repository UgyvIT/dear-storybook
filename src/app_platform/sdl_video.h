#pragma once

#include <memory>

#include "dsb/base/expected.h"

namespace dsb::app_platform {

/// SDL's video and events subsystems, initialized for the lifetime of the object. Only one may
/// exist at a time; everything else SDL creates must be destroyed before it.
class SdlVideo {
 public:
  /// Initializes SDL video. Fails with ErrorCode::kUnsupported when no video driver can start,
  /// for example without a display.
  [[nodiscard]] static Expected<std::unique_ptr<SdlVideo>> Start();

  SdlVideo(const SdlVideo&) = delete;
  SdlVideo& operator=(const SdlVideo&) = delete;
  SdlVideo(SdlVideo&&) = delete;
  SdlVideo& operator=(SdlVideo&&) = delete;
  ~SdlVideo();

  /// The UI scale of the primary display (1 at 100 %), or 1 when SDL does not know it.
  [[nodiscard]] static float PrimaryDisplayContentScale();

 private:
  SdlVideo() = default;
};

}  // namespace dsb::app_platform
