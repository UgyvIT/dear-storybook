#pragma once

#include <memory>
#include <optional>
#include <vector>

#include <imgui.h>

#include "dsb/app_platform/platform_client.h"

#include "gl_readback.h"

namespace dsb::app_platform::testing {

/// What the client saw of its live texture at the start of a frame, that is after the renderer
/// handled the requests of the previous frame.
struct TextureObservation {
  ImTextureStatus status = ImTextureStatus_Destroyed;
  ImTextureID tex_id = ImTextureID_Invalid;
  int width = 0;
  /// Whether the texture read back from the GPU equals the pixels written in the previous frame;
  /// empty when there was nothing to compare yet.
  std::optional<bool> gpu_matches_previous_pixels;
};

/// A texture the client retired and later saw destroyed.
struct RetiredTexture {
  int released_at_frame = 0;
  /// Whether its OpenGL name was gone (glIsTexture false) when its status became Destroyed:
  /// false for one retired before it had a name, which no deletion can be seen of.
  bool gl_texture_deleted = false;
};

/// How the shell configured the ImGui context, as seen by the client in Setup.
struct ContextFacts {
  float content_scale = 0.0F;
  bool docking_enabled = false;
  bool ini_file_disabled = false;
  bool renderer_has_textures = false;
};

/// A PlatformClient that streams an image through a user ImTextureData, as the workbench canvas
/// does with story images: the texture is registered with ImGui::RegisterUserTexture, gets new
/// pixels every frame queued as a whole-texture update, and on a size change is replaced by a new
/// texture while the old one is retired (WantDestroyNextFrame) and kept until the renderer has
/// destroyed it. It records what happened, for the test to check after the shell returns.
class StreamingTextureClient final : public PlatformClient {
 public:
  /// Image sizes; the image grows to `resized_width` x `resized_height` at frame
  /// `resize_at_frame` (1-based; 0 never), and the client asks to quit after `quit_at_frame`
  /// frames (0 never).
  struct Options {
    int width = 64;
    int height = 32;
    int resize_at_frame = 0;
    int resized_width = 96;
    int resized_height = 48;
    int quit_at_frame = 0;
  };

  explicit StreamingTextureClient(Options options) : options_(options) {}

  void Setup(float content_scale) override;
  void Frame() override;
  [[nodiscard]] bool WantsContinuousFrames() const override { return true; }
  [[nodiscard]] bool WantsToQuit() const override;
  void Shutdown() override { ++shutdown_calls_; }

  [[nodiscard]] int SetupCalls() const { return setup_calls_; }
  [[nodiscard]] int ShutdownCalls() const { return shutdown_calls_; }
  [[nodiscard]] int Frames() const { return frames_; }
  [[nodiscard]] const ContextFacts& Facts() const { return facts_; }
  [[nodiscard]] bool ReadbackAvailable() const { return readback_.has_value(); }
  [[nodiscard]] const std::vector<TextureObservation>& Observations() const {
    return observations_;
  }
  [[nodiscard]] const std::vector<RetiredTexture>& Retired() const { return retired_; }
  /// The live texture; after the shell returned, its renderer state shows the backend shutdown.
  [[nodiscard]] const ImTextureData& Texture() const { return *texture_; }

 private:
  // A replaced texture, kept registered until the renderer has destroyed it.
  struct Retiring {
    std::unique_ptr<ImTextureData> texture;
    GLuint gl_name = 0;  // remembered: the backend clears TexID when it destroys the texture
  };

  void CreateTexture(int width, int height);
  void ReleaseDestroyedTextures();
  void Observe();
  void Resize();
  void WritePixels();

  Options options_;
  std::optional<GlReadback> readback_;
  std::unique_ptr<ImTextureData> texture_;
  std::vector<Retiring> retiring_;
  std::vector<unsigned char> previous_pixels_;
  std::vector<TextureObservation> observations_;
  std::vector<RetiredTexture> retired_;
  ContextFacts facts_;
  int setup_calls_ = 0;
  int shutdown_calls_ = 0;
  int frames_ = 0;
};

}  // namespace dsb::app_platform::testing
