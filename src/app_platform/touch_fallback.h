#pragma once

#include <cstdint>
#include <optional>

#include "dsb/app_platform/platform_client.h"

struct ImGuiIO;

namespace dsb::app_platform {

/// The mouse a client that does not take touches (PlatformClient::Touch) gets from them: the
/// first finger down moves the mouse and holds its left button, so that a tap clicks and a drag
/// drags; other fingers are ignored until it lifts. After a lift the mouse leaves the window,
/// so that nothing stays hovered under a finger that is gone, and a cancelled touch lifts the
/// button outside the window, so that it clicks nothing.
class TouchMouse {
 public:
  void Feed(const TouchEvent& event, ImGuiIO& io);

 private:
  std::optional<std::int64_t> finger_;  ///< The finger that is the mouse, while it is down.
};

}  // namespace dsb::app_platform
