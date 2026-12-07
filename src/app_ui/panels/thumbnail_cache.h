#pragma once

#include <compare>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/image/image.h"

#include "canvas_texture.h"

namespace dsb::app_ui {

/// Small pictures of stories for the Docs panel's gallery, one texture per story, mode and size.
///
/// Rendering a story takes a moment, so asking for a picture only queues it, and RenderNext
/// renders one queued picture per call: a panel calls it once a frame, opening it never stalls
/// and the pictures arrive one after another. Beyond `capacity` pictures, the one asked for
/// least recently makes room, unless it was asked for in this frame: its texture may already
/// be in the frame's draw lists.
class ThumbnailCache {
 public:
  /// Draws `story` in `mode` for a thumbnail, at most `side` pixels wide and high.
  using Renderer =
      std::function<Expected<Image>(const std::string& story, const std::string& mode, int side)>;

  enum class State { kPending, kReady, kFailed };

  /// What Get() knows about a picture; `texture` is set when it is ready.
  struct Thumbnail {
    State state = State::kPending;
    const CanvasTexture* texture = nullptr;
  };

  explicit ThumbnailCache(std::size_t capacity = 48) : capacity_(capacity) {}

  /// The picture of `story` in `mode`, at most `side` pixels wide and high, queued when it is
  /// not known yet. One of another side, for another interface size, is another picture.
  [[nodiscard]] Thumbnail Get(const std::string& story, const std::string& mode, int side);

  /// Renders the oldest queued picture with `render` and uploads it, and lets go of dropped
  /// pictures whose textures the backend has destroyed. Call once per frame, between NewFrame
  /// and Render, with the context the textures belong to current. Returns whether there was a
  /// picture to render.
  bool RenderNext(const Renderer& render);

  /// Pictures known, ready or not.
  [[nodiscard]] std::size_t Size() const noexcept { return entries_.size(); }
  /// Pictures waiting to be rendered.
  [[nodiscard]] std::size_t Queued() const noexcept { return queue_.size(); }

  /// Frees every texture; see CanvasTexture::Release.
  void Release();

 private:
  struct Key {
    std::string story;
    std::string mode;
    int side = 0;
    auto operator<=>(const Key&) const = default;
  };

  struct Entry {
    State state = State::kPending;
    CanvasTexture texture;
    int used = 0;  ///< The ImGui frame that last asked for it.
  };

  void EvictLeastRecent();

  std::size_t capacity_;
  std::map<Key, std::unique_ptr<Entry>> entries_;
  std::vector<Key> queue_;  ///< Oldest first.
  /// Dropped pictures whose textures the backend has yet to destroy.
  std::vector<std::unique_ptr<Entry>> evicted_;
};

}  // namespace dsb::app_ui
