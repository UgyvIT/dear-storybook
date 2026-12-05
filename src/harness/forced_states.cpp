#include "forced_states.h"

#include <imgui_internal.h>

namespace dsb::harness {

void ForcedStates::BeforeFrame(FrameInput& input, ImGuiIO& io) {
  io.ConfigNavCursorVisibleAlways = forced_.focus;
  mouse_on_target_ = (forced_.hover || forced_.pressed) && previous_.has_value();
  if (!mouse_on_target_) {
    return;
  }
  input.mouse_inside = true;
  input.mouse_x = (previous_->min.x + previous_->max.x) * 0.5F;
  input.mouse_y = (previous_->min.y + previous_->max.y) * 0.5F;
  input.mouse_down = {forced_.pressed && frames_on_target_ > 0, false, false};
}

void ForcedStates::BeginStory() const {
  if (forced_.disabled) {
    ImGui::BeginDisabled();
  }
}

void ForcedStates::EndStory() {
  if (!current_) {
    TakeLastItem();
  }
  if (forced_.disabled) {
    ImGui::EndDisabled();
  }
}

void ForcedStates::MarkTarget() {
  TakeLastItem();
}

void ForcedStates::AfterFrame() noexcept {
  previous_ = current_;
  current_.reset();
  frames_on_target_ = mouse_on_target_ ? frames_on_target_ + 1 : 0;
}

void ForcedStates::Reset() noexcept {
  previous_.reset();
  current_.reset();
  mouse_on_target_ = false;
  frames_on_target_ = 0;
}

int ForcedStates::ExtraSettleFrames() const noexcept {
  return (forced_.hover || forced_.pressed) ? 3 : 0;
}

void ForcedStates::TakeLastItem() {
  const ImVec2 min = ImGui::GetItemRectMin();
  const ImVec2 max = ImGui::GetItemRectMax();
  if (max.x <= min.x || max.y <= min.y) {
    return;  // nothing submitted yet
  }
  current_ = TargetItem{.id = ImGui::GetItemID(), .min = min, .max = max};
  // FocusItem acts on the last item, so this is the one moment the target can take focus.
  if (forced_.focus && current_->id != 0 && ImGui::GetFocusID() != current_->id) {
    ImGui::FocusItem();
  }
}

}  // namespace dsb::harness
