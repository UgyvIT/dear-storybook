#include "canvas_texture.h"

#include <cstdint>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/image/image.h"

#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

constexpr Rgba8 kRed{.r = 220, .g = 40, .b = 40, .a = 255};
constexpr Rgba8 kGreen{.r = 30, .g = 200, .b = 90, .a = 255};

class CanvasTextureTest : public ::testing::Test {
 protected:
  // The font atlas registers its texture in the first frame; count from there.
  CanvasTextureTest() : baseline_(TexturesAfterAFrame(ui_)) {}

  // Updates the texture to `image` and draws it 1:1; returns where it landed.
  ImVec2 Show(const Image& image, int frames = 2) { return Show(image, 0, frames); }
  ImVec2 Show(const Image& image, std::uint64_t version, int frames = 2) {
    ImVec2 at;
    ui_.Frames(
        [&] {
          texture_.Update(image, version);
          at = ImGui::GetCursorScreenPos();
          ImGui::Image(texture_.Ref(), texture_.Size());
        },
        frames);
    return at;
  }

  // The colour drawn at `at` after the last frame.
  [[nodiscard]] Rgba8 PixelAt(ImVec2 at) {
    return ui_.Render().At(static_cast<int>(at.x) + 1, static_cast<int>(at.y) + 1);
  }

  [[nodiscard]] static int Textures() { return ImGui::GetPlatformIO().Textures.Size; }

  static int TexturesAfterAFrame(UiHarness& ui) {
    ui.Frames([] {}, 1);
    return Textures();
  }

  UiHarness ui_;
  int baseline_;
  CanvasTexture texture_;  // declared last: released while the harness context still exists
};

TEST_F(CanvasTextureTest, StartsEmpty) {
  EXPECT_TRUE(texture_.Empty());
  EXPECT_EQ(texture_.Size().x, 0.0F);
  EXPECT_EQ(texture_.Ref().GetTexID(), ImTextureID_Invalid);
}

TEST_F(CanvasTextureTest, ShowsTheImage) {
  const ImVec2 at = Show(Image(8, 6, kRed));
  EXPECT_EQ(texture_.Size().x, 8.0F);
  EXPECT_EQ(texture_.Size().y, 6.0F);
  EXPECT_EQ(PixelAt(at), kRed);
}

TEST_F(CanvasTextureTest, UploadsNewPixelsOfTheSameSize) {
  static_cast<void>(Show(Image(8, 6, kRed)));
  const ImVec2 at = Show(Image(8, 6, kGreen));
  EXPECT_EQ(PixelAt(at), kGreen);
  EXPECT_EQ(Textures(), baseline_ + 1);
}

TEST_F(CanvasTextureTest, ReplacesTheTextureWhenTheSizeChanges) {
  static_cast<void>(Show(Image(8, 6, kRed)));
  const ImVec2 at = Show(Image(12, 4, kGreen), 4);  // the old texture is destroyed meanwhile
  EXPECT_EQ(texture_.Size().x, 12.0F);
  EXPECT_EQ(PixelAt(at), kGreen);
  EXPECT_EQ(Textures(), baseline_ + 1);
}

TEST_F(CanvasTextureTest, KeepsThePictureWhenTheImageIsEmpty) {
  static_cast<void>(Show(Image(8, 6, kRed)));
  const ImVec2 at = Show(Image());
  EXPECT_EQ(PixelAt(at), kRed);
}

TEST_F(CanvasTextureTest, SkipsAPictureItShowsAlready) {
  constexpr std::uint64_t kVersion = 7;
  ui_.Frames([&] { texture_.Update(Image(8, 6, kRed), kVersion); }, 1);
  // The same version stands for the same pixels: these are not even looked at.
  ImVec2 at = Show(Image(8, 6, kGreen), kVersion);
  EXPECT_EQ(PixelAt(at), kRed);
  at = Show(Image(8, 6, kGreen), kVersion + 1);
  EXPECT_EQ(PixelAt(at), kGreen);
}

TEST_F(CanvasTextureTest, CopiesOnlyWhatChangedSinceThePictureItShows) {
  constexpr std::uint64_t kVersion = 7;
  ui_.Frames([&] { texture_.Update(Image(8, 6, kRed), kVersion); }, 1);
  // The change names the picture shown: only its rectangle is taken from the new image.
  ImVec2 at;
  ui_.Frames(
      [&] {
        texture_.Update(Image(8, 6, kGreen), kVersion + 1,
                        {.since = kVersion, .rect = {.x = 4, .y = 0, .width = 4, .height = 6}});
        at = ImGui::GetCursorScreenPos();
        ImGui::Image(texture_.Ref(), texture_.Size());
      },
      2);
  EXPECT_EQ(PixelAt(at), kRed);
  EXPECT_EQ(PixelAt({at.x + 5, at.y + 4}), kGreen);
}

TEST_F(CanvasTextureTest, CopiesAllOfAPictureChangedFromAnotherOne) {
  constexpr std::uint64_t kVersion = 7;
  ui_.Frames([&] { texture_.Update(Image(8, 6, kRed), kVersion); }, 1);
  // A change since a picture it never showed (another session's, a skipped one) says nothing.
  ImVec2 at;
  ui_.Frames(
      [&] {
        texture_.Update(Image(8, 6, kGreen), kVersion + 2,
                        {.since = kVersion + 1, .rect = {.x = 4, .y = 0, .width = 4, .height = 6}});
        at = ImGui::GetCursorScreenPos();
        ImGui::Image(texture_.Ref(), texture_.Size());
      },
      2);
  EXPECT_EQ(PixelAt(at), kGreen);
}

TEST_F(CanvasTextureTest, ReleasesItsTextures) {
  static_cast<void>(Show(Image(8, 6, kRed)));
  static_cast<void>(Show(Image(12, 4, kGreen), 1));  // the old one is still retiring
  texture_.Release();
  EXPECT_TRUE(texture_.Empty());
  EXPECT_EQ(Textures(), baseline_);
}

}  // namespace
}  // namespace dsb::app_ui
