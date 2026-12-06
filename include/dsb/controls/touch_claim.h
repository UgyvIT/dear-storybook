#pragma once

#include <imgui.h>

namespace dsb::controls {

/// For an item that uses a drag itself: a slider, a splitter, a drag handle, a canvas. Call it
/// right after submitting the item, every frame. A touch drag that starts on the item then stays
/// a drag of the item instead of scrolling the window under it.
void ClaimTouchDrag();

/// Whether the item `id` claimed touch drags (ClaimTouchDrag) in the current or the last frame
/// of the current Dear ImGui context.
[[nodiscard]] bool ClaimsTouchDrag(ImGuiID id);

}  // namespace dsb::controls
