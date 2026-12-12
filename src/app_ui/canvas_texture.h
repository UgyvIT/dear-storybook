#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include <imgui.h>

#include "dsb/harness/story_session.h"
#include "dsb/image/image.h"

namespace dsb::app_ui {

/// The story's capture as a texture of the workbench's ImGui context, so the canvas panel can
/// draw it with ImGui::Image at any zoom. The pixels live in a user ImTextureData that the
/// renderer backend (OpenGL in the window, the software renderer in tests) uploads whenever
/// they change. A size change replaces the texture; the old one stays registered until the
/// backend has destroyed it, as ImGui requires.
///
/// Every call needs the context it was first updated in to be current; Release() (or the
/// destructor) must run while that context still exists.
class CanvasTexture {
 public:
  CanvasTexture() = default;
  CanvasTexture(const CanvasTexture&) = delete;
  CanvasTexture& operator=(const CanvasTexture&) = delete;
  CanvasTexture(CanvasTexture&&) = delete;
  CanvasTexture& operator=(CanvasTexture&&) = delete;
  ~CanvasTexture();

  /// Shows `image` from the next draw on. Call between NewFrame and Render. An empty image
  /// keeps the current picture (a story that fails keeps its last good frame on screen). A
  /// non-zero `version` names the picture (StorySession::CaptureVersion): the version shown
  /// already is neither copied nor uploaded again.
  ///
  /// `change` says where `image` differs from an earlier picture (StorySession::CaptureDamage):
  /// when that is the one shown, only `change.rect` is copied and uploaded (ADR 0005).
  void Update(const Image& image, std::uint64_t version = 0, harness::CaptureChange change = {});

  /// The texture to draw; empty (no texture id) before the first image.
  [[nodiscard]] ImTextureRef Ref() const noexcept;
  /// The image size in pixels; 0 x 0 before the first image.
  [[nodiscard]] ImVec2 Size() const noexcept;
  [[nodiscard]] bool Empty() const noexcept { return current_ == nullptr; }

  /// Has the backend destroy the textures, as for a picture no longer wanted: Empty() from now
  /// on, while the object keeps them until the backend has done so (see Retired()).
  void Retire();
  /// Whether the backend has destroyed every texture it was asked to, so that the object may
  /// go. Call between NewFrame and Render.
  [[nodiscard]] bool Retired();

  /// Unregisters and frees every texture. A GPU texture the backend made for them goes with the
  /// GPU context: call this at shutdown, after the last frame; before then, Retire().
  void Release();

 private:
  void Replace(int width, int height);
  void Copy(const Image& image, const Rect& rect);
  void FreeRetired();

  ImGuiContext* context_ = nullptr;
  std::uint64_t version_ = 0;  // of the picture in current_; 0: unnamed
  std::unique_ptr<ImTextureData> current_;
  std::vector<std::unique_ptr<ImTextureData>> retired_;
};

}  // namespace dsb::app_ui
