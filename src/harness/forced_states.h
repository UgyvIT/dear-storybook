#pragma once

#include <optional>

#include <imgui.h>

#include "dsb/core/forced_state.h"
#include "dsb/harness/frame_input.h"

namespace dsb::harness {

/// The item forced states apply to, in canvas pixels.
struct TargetItem {
  ImGuiID id = 0;  ///< 0 for items without an ID (plain text): they can be hovered, not focused.
  ImVec2 min{};
  ImVec2 max{};
};

/// Applies a session's ForcedState to its story frames, so hover, pressed, focus and disabled
/// looks can be reviewed and snapshot without driving the mouse. The target is the item the
/// story marks with Ctx::MarkTarget during a frame, or else the last item it submits.
///
/// - hover: the mouse rests on the centre of the previous frame's target;
/// - pressed: the left button is held too, from the second frame on the target, since ImGui
///   activates an item only for a press that starts on it;
/// - focus: the target takes keyboard focus when it is submitted, and the focus ring is
///   always visible;
/// - disabled: the whole story is drawn inside BeginDisabled.
///
/// loading and error reach the story only through Ctx::Forced().
class ForcedStates {
 public:
  explicit ForcedStates(const ForcedState& forced) noexcept : forced_(forced) {}

  /// Before NewFrame: moves the mouse of `input` onto the target and sets the focus ring.
  void BeforeFrame(FrameInput& input, ImGuiIO& io);
  /// Inside the story window, around the story.
  void BeginStory() const;
  void EndStory();
  /// Right after the item the story marks (Ctx::MarkTarget).
  void MarkTarget();
  /// After Render: this frame's target becomes the next frame's.
  void AfterFrame() noexcept;
  /// Forgets the target, for a new context.
  void Reset() noexcept;

  /// The frames Settle adds for hover and press: one to find the target, one to move the mouse
  /// onto it and one to press, all before the settling frame, so delayed tooltips of the
  /// target appear too.
  [[nodiscard]] int ExtraSettleFrames() const noexcept;

 private:
  void TakeLastItem();

  ForcedState forced_;
  std::optional<TargetItem> previous_;  // the target the mouse is placed on
  std::optional<TargetItem> current_;   // the target of the frame being drawn
  bool mouse_on_target_ = false;
  int frames_on_target_ = 0;
};

}  // namespace dsb::harness
