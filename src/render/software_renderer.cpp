#include "dsb/render/software_renderer.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>

#include <imgui.h>

#include "quad_raster.h"
#include "scissor.h"
#include "texture_registry.h"
#include "triangle_raster.h"

namespace dsb::render {
namespace {

constexpr const char* kBackendName = "dsb_software_renderer";

// The capabilities this backend declares. ImGui flags are plain ints, hence the casts.
constexpr auto kBackendFlags = static_cast<unsigned>(ImGuiBackendFlags_RendererHasTextures)
                               | static_cast<unsigned>(ImGuiBackendFlags_RendererHasVtxOffset);

// The standard draw callbacks. Render state is fixed and sampling is always bilinear, so
// they need no action; recognising them keeps them out of skipped_callbacks.
void ResetRenderState(const ImDrawList* /*list*/, const ImDrawCmd* /*command*/) {}
void SetSamplerLinear(const ImDrawList* /*list*/, const ImDrawCmd* /*command*/) {}
void SetSamplerNearest(const ImDrawList* /*list*/, const ImDrawCmd* /*command*/) {}
void SetSamplerFromTex(const ImDrawList* /*list*/, const ImDrawCmd* /*command*/) {}

bool IsStandardCallback(ImDrawCallback callback) {
  return callback == &ResetRenderState || callback == &SetSamplerLinear
         || callback == &SetSamplerNearest || callback == &SetSamplerFromTex;
}

// Whether the six indices at `i` are triangles (a, b, c) and (a, c, d), as ImGui emits
// rectangles.
bool IsRectanglePattern(std::span<const ImDrawIdx> indices, std::size_t i) {
  return i + 5 < indices.size() && indices[i + 3] == indices[i] && indices[i + 4] == indices[i + 2];
}

std::uint8_t Channel(ImU32 colour, unsigned shift) {
  return static_cast<std::uint8_t>((colour >> shift) & 0xFFU);
}

// Draws the commands of one ImDrawData into one target.
class FrameRenderer {
 public:
  FrameRenderer(const ImDrawData& draw_data, const TextureRegistry& textures, Image& target,
                const Rect& limit)
      : draw_data_(&draw_data), textures_(&textures), target_(&target), limit_(limit) {}

  void Draw(const ImDrawList& list) {
    const std::span<const ImDrawVert> vertices(list.VtxBuffer.Data,
                                               static_cast<std::size_t>(list.VtxBuffer.Size));
    const std::span<const ImDrawIdx> indices(list.IdxBuffer.Data,
                                             static_cast<std::size_t>(list.IdxBuffer.Size));
    for (const ImDrawCmd& command : list.CmdBuffer) {
      if (command.UserCallback != nullptr) {
        stats_.skipped_callbacks += IsStandardCallback(command.UserCallback) ? 0 : 1;
      } else if (command.VtxOffset > vertices.size() || command.IdxOffset > indices.size()
                 || command.ElemCount > indices.size() - command.IdxOffset) {
        ++stats_.malformed_commands;
      } else {
        Draw(command, vertices.subspan(command.VtxOffset),
             indices.subspan(command.IdxOffset, command.ElemCount));
      }
    }
  }

  [[nodiscard]] RenderStats Stats() const {
    RenderStats stats = stats_;
    stats.triangles = raster_.triangles;
    stats.quads_fast_path = raster_.quads;
    stats.pixels_shaded = raster_.pixels;
    return stats;
  }

 private:
  void Draw(const ImDrawCmd& command, std::span<const ImDrawVert> vertices,
            std::span<const ImDrawIdx> indices) {
    const Rect clip = ScissorRect(
        {command.ClipRect.x, command.ClipRect.y, command.ClipRect.z, command.ClipRect.w},
        draw_data_->DisplayPos.x, draw_data_->DisplayPos.y, draw_data_->FramebufferScale.x,
        draw_data_->FramebufferScale.y, target_->Bounds());
    if (clip.Empty() || indices.empty()) {
      return;
    }
    if (!std::ranges::all_of(indices, [&](ImDrawIdx index) { return index < vertices.size(); })) {
      ++stats_.malformed_commands;
      return;
    }
    const std::optional<TextureView> texture = textures_->Find(command.GetTexID());
    if (!texture) {
      ++stats_.unknown_textures;
      return;
    }
    // After the checks above, so that a limit changes what is drawn, never what is counted.
    const Rect limited = Intersect(clip, limit_);
    if (limited.Empty()) {
      return;
    }
    const auto vertex = [&](std::size_t i) { return ToRaster(vertices[indices[i]]); };
    std::size_t i = 0;
    while (i + 2 < indices.size()) {
      const std::array<RasterVertex, 3> triangle{vertex(i), vertex(i + 1), vertex(i + 2)};
      if (IsRectanglePattern(indices, i)) {
        const std::optional<QuadSetup> quad =
            SetupQuad({triangle[0], triangle[1], triangle[2], vertex(i + 5)});
        if (quad) {
          RasterizeQuad(*quad, *texture, limited, *target_, raster_);
          i += 6;
          continue;
        }
      }
      RasterizeTriangle(triangle, *texture, limited, *target_, raster_);
      i += 3;
    }
  }

  [[nodiscard]] RasterVertex ToRaster(const ImDrawVert& vertex) const {
    const float x = (vertex.pos.x - draw_data_->DisplayPos.x) * draw_data_->FramebufferScale.x;
    const float y = (vertex.pos.y - draw_data_->DisplayPos.y) * draw_data_->FramebufferScale.y;
    return {
        .position = ToFixed(x, y),
        .u = vertex.uv.x,
        .v = vertex.uv.y,
        .colour = {Channel(vertex.col, IM_COL32_R_SHIFT), Channel(vertex.col, IM_COL32_G_SHIFT),
                   Channel(vertex.col, IM_COL32_B_SHIFT), Channel(vertex.col, IM_COL32_A_SHIFT)}};
  }

  // Never null: set from references by the constructor.
  const ImDrawData* draw_data_;
  const TextureRegistry* textures_;
  Image* target_;
  Rect limit_;  // drawing stops at it: the target's bounds, or less (RenderWithin)
  RasterStats raster_;
  RenderStats stats_;
};

}  // namespace

class SoftwareRenderer::Impl {
 public:
  TextureRegistry textures;
};

SoftwareRenderer::SoftwareRenderer() : impl_(std::make_unique<Impl>()) {}
SoftwareRenderer::SoftwareRenderer(SoftwareRenderer&&) noexcept = default;
SoftwareRenderer& SoftwareRenderer::operator=(SoftwareRenderer&&) noexcept = default;
SoftwareRenderer::~SoftwareRenderer() = default;

void SoftwareRenderer::SetupBackend(ImGuiIO& io, ImGuiPlatformIO& platform_io) {
  IM_ASSERT(io.BackendRendererUserData == nullptr && "A renderer backend is already set up");
  // Marks the context as owned: ImGui::DestroyContext then insists on Shutdown first.
  io.BackendRendererUserData = impl_.get();
  io.BackendRendererName = kBackendName;
  io.BackendFlags =
      static_cast<ImGuiBackendFlags>(static_cast<unsigned>(io.BackendFlags) | kBackendFlags);
  // A fixed limit (a GPU backend reports its hardware's) keeps the atlas layout identical.
  platform_io.Renderer_TextureMaxWidth = kMaxImageExtent;
  platform_io.Renderer_TextureMaxHeight = kMaxImageExtent;
  platform_io.DrawCallback_ResetRenderState = &ResetRenderState;
  platform_io.DrawCallback_SetSamplerLinear = &SetSamplerLinear;
  platform_io.DrawCallback_SetSamplerNearest = &SetSamplerNearest;
  platform_io.DrawCallback_SetSamplerFromTex = &SetSamplerFromTex;
}

void SoftwareRenderer::Render(const ImDrawData& draw_data, Image& target, RenderStats* stats) {
  RenderWithin(draw_data, target, target.Bounds(), stats);
}

void SoftwareRenderer::RenderWithin(const ImDrawData& draw_data, Image& target, const Rect& limit,
                                    RenderStats* stats) {
  impl_->textures.Process(draw_data.Textures);
  FrameRenderer frame(draw_data, impl_->textures, target, Intersect(limit, target.Bounds()));
  if (draw_data.Valid && !target.Empty()) {
    for (const ImDrawList* list : draw_data.CmdLists) {
      frame.Draw(*list);
    }
  }
  if (stats != nullptr) {
    *stats = frame.Stats();
  }
}

std::uint64_t SoftwareRenderer::TextureGeneration() const noexcept {
  return impl_->textures.Generation();
}

std::size_t SoftwareRenderer::TextureCount() const noexcept {
  return impl_->textures.Size();
}

void SoftwareRenderer::Shutdown(ImGuiIO& io, ImGuiPlatformIO& platform_io) {
  impl_->textures.DestroyAll(platform_io.Textures);
  io.BackendRendererUserData = nullptr;
  io.BackendRendererName = nullptr;
  io.BackendFlags =
      static_cast<ImGuiBackendFlags>(static_cast<unsigned>(io.BackendFlags) & ~kBackendFlags);
  // The texture size limit and the draw callbacks, as SetupBackend set them.
  platform_io.ClearRendererHandlers();
}

}  // namespace dsb::render
