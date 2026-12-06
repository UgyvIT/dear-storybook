#include "dsb/controls/touch_claim.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace dsb::controls {
namespace {

// The items that claimed touch drags, per frame of one context.
struct Claims {
  const ImGuiContext* context = nullptr;
  int frame = 0;
  std::vector<ImGuiID> current;   ///< This frame's.
  std::vector<ImGuiID> previous;  ///< The last frame's: a drag is decided between frames.
};

// The current context's claims, rolled over to its current frame. One UI thread draws a context,
// and a thread draws one context at a time.
Claims& CurrentClaims() {
  thread_local Claims claims;
  const ImGuiContext* context = ImGui::GetCurrentContext();
  const int frame = ImGui::GetFrameCount();
  if (claims.context != context) {
    claims = Claims{.context = context, .frame = frame, .current = {}, .previous = {}};
  } else if (claims.frame != frame) {
    claims.previous =
        frame == claims.frame + 1 ? std::move(claims.current) : std::vector<ImGuiID>{};
    claims.current.clear();
    claims.frame = frame;
  }
  return claims;
}

}  // namespace

void ClaimTouchDrag() {
  const ImGuiID id = ImGui::GetItemID();
  if (id != 0) {
    CurrentClaims().current.push_back(id);
  }
}

bool ClaimsTouchDrag(ImGuiID id) {
  if (id == 0) {
    return false;
  }
  const Claims& claims = CurrentClaims();
  return std::ranges::find(claims.current, id) != claims.current.end()
         || std::ranges::find(claims.previous, id) != claims.previous.end();
}

}  // namespace dsb::controls
