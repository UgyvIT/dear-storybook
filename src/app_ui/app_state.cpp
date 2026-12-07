#include "app_state.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace dsb::app_ui {
namespace {

constexpr std::array<float, 13> kZoomStops{
    0.25F, 1.0F / 3.0F, 0.5F, 2.0F / 3.0F, 0.75F, 1.0F, 1.25F, 1.5F, 2.0F, 3.0F, 4.0F, 6.0F, 8.0F,
};

// Zooms closer to a stop than this count as that stop, so a value that went through a text
// round trip (0.333 for a third) does not get stuck one step short.
constexpr float kStopTolerance = 0.005F;

// NaN compares false with every stop; treat it as 100 % instead of jumping to an end.
float Sanitized(float zoom) noexcept {
  return std::isnan(zoom) ? 1.0F : zoom;
}

void Remove(std::vector<std::string>& ids, std::string_view id) {
  std::erase_if(ids, [id](const std::string& entry) { return entry == id; });
}

}  // namespace

bool CanvasOptions::operator==(const CanvasOptions& other) const {
  return zoom == other.zoom && fit == other.fit && rulers == other.rulers && grid == other.grid
         && frame == other.frame && pan.x == other.pan.x && pan.y == other.pan.y
         && background == other.background;
}

void AddRecent(AppState& state, std::string_view story_id) {
  if (story_id.empty()) {
    return;
  }
  Remove(state.recents, story_id);
  state.recents.insert(state.recents.begin(), std::string(story_id));
  if (state.recents.size() > kMaxRecents) {
    state.recents.resize(kMaxRecents);
  }
}

bool ToggleFavourite(AppState& state, std::string_view story_id) {
  if (story_id.empty()) {
    return false;
  }
  if (IsFavourite(state, story_id)) {
    Remove(state.favourites, story_id);
    return false;
  }
  state.favourites.emplace_back(story_id);
  return true;
}

bool IsFavourite(const AppState& state, std::string_view story_id) {
  return std::ranges::find(state.favourites, story_id) != state.favourites.end();
}

void ForgetMissingStories(AppState& state, const Registry& registry) {
  const auto missing = [&registry](const std::string& id) {
    return registry.FindStory(id) == nullptr;
  };
  std::erase_if(state.favourites, missing);
  std::erase_if(state.recents, missing);
  if (!state.selected_story_id.empty() && missing(state.selected_story_id)) {
    state.selected_story_id.clear();
  }
}

std::span<const float> ZoomStops() noexcept {
  return kZoomStops;
}

float ZoomIn(float zoom) noexcept {
  zoom = Sanitized(zoom);
  const auto next =
      std::ranges::find_if(kZoomStops, [zoom](float stop) { return stop > zoom + kStopTolerance; });
  return next == kZoomStops.end() ? kMaxZoom : *next;
}

float ZoomOut(float zoom) noexcept {
  zoom = Sanitized(zoom);
  const auto previous =
      std::ranges::find_if(kZoomStops.rbegin(), kZoomStops.rend(),
                           [zoom](float stop) { return stop < zoom - kStopTolerance; });
  return previous == kZoomStops.rend() ? kMinZoom : *previous;
}

float ClampZoom(float zoom) noexcept {
  return std::clamp(Sanitized(zoom), kMinZoom, kMaxZoom);
}

}  // namespace dsb::app_ui
