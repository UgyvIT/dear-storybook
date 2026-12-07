#include "touch/touch_scroll.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "touch/drag_owner.h"

namespace dsb::app_ui {
namespace {

constexpr std::array kAxes = {ImGuiAxis_X, ImGuiAxis_Y};
// How far a window's rounded scroll may lie from where the fling put it before the fling takes
// the window's instead.
constexpr float kResync = 1.0F;

float Length(ImVec2 v) {
  return std::hypot(v.x, v.y);
}

}  // namespace

void TouchScroll::Begin(ImGuiWindow* window, ImVec2 finger, double time) {
  Apply();  // what the last scroll moved since the frame began is its windows'
  Stop();
  for (const ImGuiAxis axis : kAxes) {
    const ImGuiWindow* target = ScrollTarget(window, axis);
    const std::size_t index = AxisIndex(axis);
    const ImGuiID id = target != nullptr ? target->ID : 0;
    // The window the last scroll moved keeps where it put it: its scroll takes that only in the
    // next frame.
    if (id != targets_[index]) {
      positions_[index] = target != nullptr ? target->Scroll[index] : 0.0F;
    }
    targets_[index] = id;
  }
  finger_ = finger;
  samples_.push_back({.time = time, .finger = finger});
}

void TouchScroll::Follow(ImVec2 finger, double time) {
  pending_.x += finger.x - finger_.x;
  pending_.y += finger.y - finger_.y;
  finger_ = finger;
  samples_.push_back({.time = time, .finger = finger});
  while (samples_.size() > 2 && samples_.front().time < time - config_.sample_window) {
    samples_.pop_front();
  }
}

void TouchScroll::Release(double time) {
  velocity_ = SpeedAt(time);
  samples_.clear();
  flinging_ = Length(velocity_) >= config_.min_speed;
}

bool TouchScroll::Catches() const noexcept {
  return flinging_ && Length(velocity_) >= config_.catch_speed;
}

void TouchScroll::Stop() {
  samples_.clear();
  velocity_ = ImVec2();
  flinging_ = false;
}

void TouchScroll::Update(float dt) {
  if (flinging_) {
    // The distance the exponentially slowing content covers in dt, exactly.
    const float decay = std::exp(-dt / config_.time_constant);
    const float covered = config_.time_constant * (1.0F - decay);
    pending_.x += velocity_.x * covered;
    pending_.y += velocity_.y * covered;
    velocity_ = ImVec2(velocity_.x * decay, velocity_.y * decay);
    // Along an axis the fling cannot move, the finger's speed moves nothing: it must neither keep
    // the fling going nor make a touch only catch it.
    for (const ImGuiAxis axis : kAxes) {
      if (!Moves(axis)) {
        velocity_[AxisIndex(axis)] = 0.0F;
      }
    }
    flinging_ = Length(velocity_) >= config_.stop_speed;
  }
  Apply();
}

void TouchScroll::Apply() {
  for (const ImGuiAxis axis : kAxes) {
    ImGuiWindow* window = Target(axis);
    if (window == nullptr) {
      continue;
    }
    const std::size_t index = AxisIndex(axis);
    float& position = positions_[index];
    // A scroll set in this frame shows in the window only in the next one: until then, the
    // position set stands.
    const int frame = ImGui::GetFrameCount();
    if (set_in_frame_[index] != frame && std::abs(window->Scroll[index] - position) > kResync) {
      position = window->Scroll[index];  // something else scrolled it meanwhile
    }
    if (pending_[index] == 0.0F) {
      continue;
    }
    // The content moves with the finger: down the screen shows what is above.
    position = std::clamp(position - pending_[index], 0.0F, window->ScrollMax[index]);
    if (axis == ImGuiAxis_X) {
      ImGui::SetScrollX(window, position);
    } else {
      ImGui::SetScrollY(window, position);
    }
    set_in_frame_[index] = frame;
  }
  pending_ = ImVec2();
}

ImGuiWindow* TouchScroll::Target(ImGuiAxis axis) const {
  return targets_[AxisIndex(axis)] != 0 ? ImGui::FindWindowByID(targets_[AxisIndex(axis)])
                                        : nullptr;
}

ImVec2 TouchScroll::SpeedAt(double time) {
  while (!samples_.empty() && samples_.front().time < time - config_.sample_window) {
    samples_.pop_front();
  }
  if (samples_.size() < 2) {
    return {};  // held still before lifting
  }
  const Sample& first = samples_.front();
  const Sample& last = samples_.back();
  const auto span = static_cast<float>(last.time - first.time);
  if (span <= 0.0F) {
    return {};
  }
  return {(last.finger.x - first.finger.x) / span, (last.finger.y - first.finger.y) / span};
}

// Whether the fling moves a window along `axis`: one scrolls that way, and the fling does not
// push it against its end.
bool TouchScroll::Moves(ImGuiAxis axis) const {
  const ImGuiWindow* window = Target(axis);
  const float speed = velocity_[AxisIndex(axis)];
  if (window == nullptr || speed == 0.0F) {
    return false;
  }
  const float position = positions_[AxisIndex(axis)];
  return speed > 0.0F ? position > 0.0F : position < window->ScrollMax[AxisIndex(axis)];
}

}  // namespace dsb::app_ui
