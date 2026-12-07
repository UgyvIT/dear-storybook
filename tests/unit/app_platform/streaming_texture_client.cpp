#include "streaming_texture_client.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <imgui_internal.h>

namespace dsb::app_platform::testing {
namespace {

// An opaque RGBA pattern that changes every pixel from one frame to the next.
void WritePatternPixel(unsigned char* pixel, int x, int y, int frame) {
  pixel[0] = static_cast<unsigned char>((x * 4 + frame * 16) % 256);
  pixel[1] = static_cast<unsigned char>((y * 8 + frame * 32) % 256);
  pixel[2] = static_cast<unsigned char>((frame * 50) % 256);
  pixel[3] = 0xFF;
}

GLuint GlName(const ImTextureData& texture) {
  return static_cast<GLuint>(texture.GetTexID());
}

}  // namespace

void StreamingTextureClient::Setup(float content_scale) {
  ++setup_calls_;
  const ImGuiIO& io = ImGui::GetIO();
  facts_ = ContextFacts{
      .content_scale = content_scale,
      .docking_enabled =
          (static_cast<unsigned>(io.ConfigFlags) & ImGuiConfigFlags_DockingEnable) != 0U,
      .ini_file_disabled = io.IniFilename == nullptr,
      .renderer_has_textures =
          (static_cast<unsigned>(io.BackendFlags) & ImGuiBackendFlags_RendererHasTextures) != 0U,
  };
  readback_ = GlReadback::Load();
  CreateTexture(options_.width, options_.height);
}

void StreamingTextureClient::Frame() {
  ++frames_;
  ReleaseDestroyedTextures();
  Observe();
  if (frames_ == options_.resize_at_frame) {
    Resize();
  }
  WritePixels();
  ImGui::Begin("Canvas");
  ImGui::Image(texture_->GetTexRef(),
               ImVec2(static_cast<float>(texture_->Width), static_cast<float>(texture_->Height)));
  ImGui::End();
}

bool StreamingTextureClient::WantsToQuit() const {
  return options_.quit_at_frame > 0 && frames_ >= options_.quit_at_frame;
}

void StreamingTextureClient::CreateTexture(int width, int height) {
  texture_ = std::make_unique<ImTextureData>();
  texture_->Create(ImTextureFormat_RGBA32, width, height);
  ImGui::RegisterUserTexture(texture_.get());
}

void StreamingTextureClient::ReleaseDestroyedTextures() {
  const auto destroyed = [](const Retiring& retiring) {
    return retiring.texture->Status == ImTextureStatus_Destroyed;
  };
  for (const Retiring& retiring : retiring_) {
    if (destroyed(retiring)) {
      retired_.push_back(RetiredTexture{
          .released_at_frame = frames_,
          .gl_texture_deleted = retiring.gl_name != 0 && readback_.has_value()
                                && !readback_->IsTexture(retiring.gl_name),
      });
      ImGui::UnregisterUserTexture(retiring.texture.get());
    }
  }
  std::erase_if(retiring_, destroyed);
}

void StreamingTextureClient::Observe() {
  TextureObservation observation{
      .status = texture_->Status,
      .tex_id = texture_->GetTexID(),
      .width = texture_->Width,
      .gpu_matches_previous_pixels = std::nullopt,
  };
  const bool uploaded = texture_->Status == ImTextureStatus_OK
                        && texture_->GetTexID() != ImTextureID_Invalid && !previous_pixels_.empty();
  if (uploaded && readback_.has_value()) {
    observation.gpu_matches_previous_pixels =
        readback_->TexturePixels(GlName(*texture_), texture_->Width, texture_->Height)
        == previous_pixels_;
  }
  observations_.push_back(observation);
}

void StreamingTextureClient::Resize() {
  // Destruction is queued for the next frame (the texture may still be drawn in this one); the
  // texture stays registered until the renderer reports it Destroyed.
  texture_->WantDestroyNextFrame = true;
  const GLuint gl_name = GlName(*texture_);
  retiring_.push_back(Retiring{.texture = std::move(texture_), .gl_name = gl_name});
  CreateTexture(options_.resized_width, options_.resized_height);
  previous_pixels_.clear();
}

void StreamingTextureClient::WritePixels() {
  ImTextureData& texture = *texture_;
  auto* const pixels = static_cast<unsigned char*>(texture.GetPixels());
  for (int y = 0; y < texture.Height; ++y) {
    for (int x = 0; x < texture.Width; ++x) {
      WritePatternPixel(pixels + (static_cast<std::ptrdiff_t>(y) * texture.Width + x) * 4, x, y,
                        frames_);
    }
  }
  previous_pixels_.assign(pixels, pixels + texture.GetSizeInBytes());
  // A texture still waiting for creation uploads all its pixels anyway.
  if (texture.Status != ImTextureStatus_WantCreate) {
    ImTextureDataQueueUpload(&texture, 0, 0, texture.Width, texture.Height);
  }
}

}  // namespace dsb::app_platform::testing
