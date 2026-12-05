#include "panels/thumbnail_cache.h"

#include <algorithm>

#include <imgui.h>

namespace dsb::app_ui {

ThumbnailCache::Thumbnail ThumbnailCache::Get(const std::string& story, const std::string& mode) {
  Key key{story, mode};
  auto found = entries_.find(key);
  if (found == entries_.end()) {
    if (entries_.size() >= capacity_) {
      EvictLeastRecent();
    }
    queue_.push_back(key);
    found = entries_.emplace(std::move(key), std::make_unique<Entry>()).first;
  }
  Entry& entry = *found->second;
  entry.used = ImGui::GetFrameCount();
  return {.state = entry.state, .texture = entry.state == State::kReady ? &entry.texture : nullptr};
}

bool ThumbnailCache::RenderNext(const Renderer& render) {
  if (queue_.empty()) {
    return false;
  }
  const Key key = queue_.front();
  queue_.erase(queue_.begin());
  const auto found = entries_.find(key);
  if (found == entries_.end()) {
    return false;  // evicted while it waited
  }
  Entry& entry = *found->second;
  const Expected<Image> image = render(key.first, key.second);
  if (!image || image->Empty()) {
    entry.state = State::kFailed;
    return true;
  }
  entry.texture.Update(*image);
  entry.state = State::kReady;
  return true;
}

void ThumbnailCache::Release() {
  for (auto& [key, entry] : entries_) {
    entry->texture.Release();
  }
  entries_.clear();
  queue_.clear();
}

void ThumbnailCache::EvictLeastRecent() {
  const auto oldest =
      std::ranges::min_element(entries_, {}, [](const auto& item) { return item.second->used; });
  if (oldest == entries_.end() || oldest->second->used >= ImGui::GetFrameCount()) {
    return;  // every picture is on screen: going over capacity beats a dangling texture
  }
  std::erase(queue_, oldest->first);
  oldest->second->texture.Release();
  entries_.erase(oldest);
}

}  // namespace dsb::app_ui
