#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

#include "dsb/image/image.h"

struct ImDrawData;
struct ImGuiIO;
struct ImGuiPlatformIO;

namespace dsb::render {

/// What one Render call did.
struct RenderStats {
  std::int64_t triangles = 0;           ///< Triangles that reached their clip rectangle.
  std::int64_t quads_fast_path = 0;     ///< Rectangles drawn without triangle setup.
  std::int64_t pixels_shaded = 0;       ///< Pixels blended.
  std::int64_t skipped_callbacks = 0;   ///< User callbacks a software renderer cannot run.
  std::int64_t unknown_textures = 0;    ///< Draw commands whose texture this renderer never saw.
  std::int64_t malformed_commands = 0;  ///< Draw commands indexing outside their buffers.

  bool operator==(const RenderStats&) const = default;
};

/// A Dear ImGui renderer backend that draws into an Image instead of a GPU. Coverage, sampling
/// and blending are integer arithmetic, so the same ImDrawData gives the same pixels on every
/// platform. One instance serves one ImGui context.
class SoftwareRenderer {
 public:
  SoftwareRenderer();
  SoftwareRenderer(const SoftwareRenderer&) = delete;
  SoftwareRenderer& operator=(const SoftwareRenderer&) = delete;
  SoftwareRenderer(SoftwareRenderer&&) noexcept;
  SoftwareRenderer& operator=(SoftwareRenderer&&) noexcept;
  ~SoftwareRenderer();

  /// Declares this renderer as the context's backend: dynamic textures, vertex offsets, the
  /// backend name and the standard draw callbacks.
  void SetupBackend(ImGuiIO& io, ImGuiPlatformIO& platform_io);

  /// Acknowledges texture requests, then draws every command of `draw_data` over `target`
  /// (which the caller has cleared). Pixels map 1:1 to (position - DisplayPos) *
  /// FramebufferScale.
  void Render(const ImDrawData& draw_data, Image& target, RenderStats* stats = nullptr);

  /// As Render, but draws only inside `limit` (target pixels): every command's scissor is cut to
  /// it, and the pixels outside it keep what `target` had. Inside `limit` the pixels are those a
  /// full Render over the same target gives, so a caller that knows where a frame differs from
  /// the one `target` shows can reset that rectangle and draw only it (ADR 0005).
  void RenderWithin(const ImDrawData& draw_data, Image& target, const Rect& limit,
                    RenderStats* stats = nullptr);

  /// Changes whenever Render acknowledges a texture request (a texture created, updated or
  /// destroyed). While it stays the same, the same ImDrawData draws the same pixels, so a caller
  /// may keep the image it rendered last.
  [[nodiscard]] std::uint64_t TextureGeneration() const noexcept;

  /// The textures it holds: created and not destroyed yet.
  [[nodiscard]] std::size_t TextureCount() const noexcept;

  /// Releases the textures this renderer acknowledged and removes the backend declarations.
  void Shutdown(ImGuiIO& io, ImGuiPlatformIO& platform_io);

 private:
  class Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace dsb::render
