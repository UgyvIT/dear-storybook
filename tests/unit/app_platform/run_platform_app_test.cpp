#include "dsb/app_platform/run_platform_app.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include <SDL3/SDL_hints.h>

#include "streaming_texture_client.h"

namespace dsb::app_platform {
namespace {

using testing::ContextFacts;
using testing::RetiredTexture;
using testing::StreamingTextureClient;
using testing::TextureObservation;

// Runs the real shell, SDL3 and OpenGL included, on SDL's offscreen video driver: EGL renders
// without a display, so no window ever appears on the desktop of whoever runs the tests.
class RunPlatformAppTest : public ::testing::Test {
 protected:
  void SetUp() override {
    // OVERRIDE also beats an SDL_VIDEO_DRIVER environment variable; SDL tries no other driver
    // when the named one fails. Set before every test, since SDL_Quit resets hints.
    ASSERT_TRUE(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "offscreen", SDL_HINT_OVERRIDE));
  }

  static WindowOptions Options(int quit_after_frames) {
    return WindowOptions{.title = "dsb_app_platform_ui_tests",
                         .width = 320,
                         .height = 240,
                         .quit_after_frames = quit_after_frames};
  }
};

// Why a test cannot run here: the machine gives the offscreen driver no OpenGL 3.2 context.
std::optional<std::string> SkipReason(const Expected<int>& result) {
  if (!result && result.error().code == ErrorCode::kUnsupported) {
    return "No offscreen OpenGL 3.2 context here: " + result.error().ToString();
  }
  return std::nullopt;
}

void ExpectRanOnce(const StreamingTextureClient& client, int frames) {
  EXPECT_EQ(client.SetupCalls(), 1);
  EXPECT_EQ(client.Frames(), frames);
  EXPECT_EQ(client.ShutdownCalls(), 1);
}

void ExpectWorkbenchContext(const ContextFacts& facts) {
  EXPECT_GT(facts.content_scale, 0.0F);
  EXPECT_TRUE(facts.docking_enabled);
  EXPECT_TRUE(facts.ini_file_disabled);
  EXPECT_TRUE(facts.renderer_has_textures);
}

void ExpectNotCreatedYet(const TextureObservation& observation) {
  EXPECT_EQ(observation.status, ImTextureStatus_WantCreate);
  EXPECT_EQ(observation.tex_id, ImTextureID_Invalid);
}

void ExpectUploaded(const TextureObservation& observation) {
  EXPECT_EQ(observation.status, ImTextureStatus_OK);
  EXPECT_NE(observation.tex_id, ImTextureID_Invalid);
  EXPECT_EQ(observation.gpu_matches_previous_pixels, true);
}

// A texture that replaced `old` and holds the pixels written in the previous frame.
void ExpectUploadedReplacement(const TextureObservation& observation,
                               const TextureObservation& old) {
  ExpectUploaded(observation);
  EXPECT_EQ(observation.width, 96);
  EXPECT_NE(observation.tex_id, old.tex_id);
}

// Frame 1 sees the texture waiting for creation, frame 2 the texture created with the pixels of
// frame 1, frame 3 the same texture updated in place with the pixels of frame 2.
void ExpectCreatedThenUpdatedInPlace(const std::vector<TextureObservation>& seen) {
  ASSERT_EQ(seen.size(), 3U);
  ExpectNotCreatedYet(seen[0]);
  ExpectUploaded(seen[1]);
  ExpectUploaded(seen[2]);
  EXPECT_EQ(seen[2].tex_id, seen[1].tex_id);
}

// Resized at frame 3: frames 4 to 6 see the new texture, with the pixels of the frame before.
void ExpectReplacedAtFrameThree(const std::vector<TextureObservation>& seen) {
  ASSERT_EQ(seen.size(), 6U);
  ExpectUploaded(seen[2]);
  EXPECT_EQ(seen[2].width, 64);
  for (std::size_t index = 3; index < seen.size(); ++index) {
    SCOPED_TRACE(index + 1);
    ExpectUploadedReplacement(seen[index], seen[2]);
  }
}

// Retired at frame 3, WantDestroy at frame 4 (destroyed by the renderer then), released at 5.
void ExpectRetiredTextureDestroyed(const std::vector<RetiredTexture>& retired) {
  ASSERT_EQ(retired.size(), 1U);
  EXPECT_EQ(retired[0].released_at_frame, 5);
  EXPECT_TRUE(retired[0].gl_texture_deleted);
}

TEST_F(RunPlatformAppTest, RunsTheClientOnADockingContextThatSupportsDynamicTextures) {
  StreamingTextureClient client({});
  const Expected<int> exit_code = RunPlatformApp(client, Options(3));
  if (const auto reason = SkipReason(exit_code)) {
    GTEST_SKIP() << *reason;
  }
  ASSERT_TRUE(exit_code) << exit_code.error().ToString();
  EXPECT_EQ(*exit_code, 0);
  ExpectRanOnce(client, 3);
  ExpectWorkbenchContext(client.Facts());
  EXPECT_EQ(ImGui::GetCurrentContext(), nullptr);
}

// Risk R3 of the plan: a user texture refreshed every frame through WantUpdates must reach the
// GPU. The texture is read back with glGetTexImage and compared with what the client wrote.
TEST_F(RunPlatformAppTest, StreamsChangingPixelsThroughAUserTexture) {
  StreamingTextureClient client({});
  const Expected<int> exit_code = RunPlatformApp(client, Options(3));
  if (const auto reason = SkipReason(exit_code)) {
    GTEST_SKIP() << *reason;
  }
  ASSERT_TRUE(exit_code) << exit_code.error().ToString();
  ASSERT_TRUE(client.ReadbackAvailable());
  ExpectCreatedThenUpdatedInPlace(client.Observations());
  // The renderer released the texture when the shell shut down.
  EXPECT_EQ(client.Texture().GetTexID(), ImTextureID_Invalid);
}

TEST_F(RunPlatformAppTest, ReplacesAUserTextureOnResizeAndDestroysTheOldOne) {
  StreamingTextureClient client({.resize_at_frame = 3});
  const Expected<int> exit_code = RunPlatformApp(client, Options(6));
  if (const auto reason = SkipReason(exit_code)) {
    GTEST_SKIP() << *reason;
  }
  ASSERT_TRUE(exit_code) << exit_code.error().ToString();
  ASSERT_TRUE(client.ReadbackAvailable());
  ExpectReplacedAtFrameThree(client.Observations());
  ExpectRetiredTextureDestroyed(client.Retired());
}

TEST_F(RunPlatformAppTest, StopsWhenTheClientWantsToQuit) {
  StreamingTextureClient client({.quit_at_frame = 2});
  const Expected<int> exit_code = RunPlatformApp(client, Options(50));
  if (const auto reason = SkipReason(exit_code)) {
    GTEST_SKIP() << *reason;
  }
  ASSERT_TRUE(exit_code) << exit_code.error().ToString();
  EXPECT_EQ(*exit_code, 0);
  ExpectRanOnce(client, 2);
}

}  // namespace
}  // namespace dsb::app_platform
