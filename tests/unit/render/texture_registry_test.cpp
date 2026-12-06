#include "texture_registry.h"

#include <cstdint>
#include <memory>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace dsb::render {
namespace {

using ::testing::AllOf;
using ::testing::Field;
using ::testing::Optional;

class TextureRegistryTest : public ::testing::Test {
 protected:
  // A texture as an ImFontAtlas hands it to the backend: pixels allocated, creation requested.
  ImTextureData& Add(ImTextureFormat format, int width, int height) {
    auto& texture = *owned_.emplace_back(std::make_unique<ImTextureData>());
    texture.Create(format, width, height);
    texture.RefCount = 1;
    texture.SetStatus(ImTextureStatus_WantCreate);
    list_.push_back(&texture);
    return texture;
  }

  // Requests destruction the way ImGui does: flagged, then unused for `unused_frames`.
  static void RequestDestroy(ImTextureData& texture, int unused_frames) {
    texture.WantDestroyNextFrame = true;
    texture.UnusedFrames = unused_frames;
    texture.SetStatus(ImTextureStatus_WantDestroy);
  }

  TextureRegistry registry_;
  std::vector<std::unique_ptr<ImTextureData>> owned_;
  ImVector<ImTextureData*> list_;
};

TEST_F(TextureRegistryTest, CreatesTexturesWithSequentialIds) {
  const ImTextureData& first = Add(ImTextureFormat_RGBA32, 4, 2);
  const ImTextureData& second = Add(ImTextureFormat_Alpha8, 8, 8);
  registry_.Process(&list_);
  EXPECT_EQ(first.GetTexID(), 1U);
  EXPECT_EQ(second.GetTexID(), 2U);
  EXPECT_EQ(first.Status, ImTextureStatus_OK);
  EXPECT_EQ(second.Status, ImTextureStatus_OK);
  EXPECT_EQ(registry_.Size(), 2U);
}

TEST_F(TextureRegistryTest, ViewsThePixelsInPlace) {
  const ImTextureData& rgba = Add(ImTextureFormat_RGBA32, 4, 2);
  const ImTextureData& alpha = Add(ImTextureFormat_Alpha8, 8, 3);
  registry_.Process(&list_);
  const std::uint8_t* rgba_pixels = rgba.Pixels;
  EXPECT_THAT(registry_.Find(rgba.GetTexID()),
              Optional(AllOf(Field(&TextureView::pixels, rgba_pixels),
                             Field(&TextureView::width, 4), Field(&TextureView::height, 2),
                             Field(&TextureView::format, TexelFormat::kRgba32))));
  EXPECT_THAT(registry_.Find(alpha.GetTexID()),
              Optional(AllOf(Field(&TextureView::width, 8), Field(&TextureView::height, 3),
                             Field(&TextureView::format, TexelFormat::kAlpha8))));
}

TEST_F(TextureRegistryTest, AcknowledgesUpdatesWithoutANewId) {
  ImTextureData& texture = Add(ImTextureFormat_RGBA32, 4, 4);
  registry_.Process(&list_);
  texture.SetStatus(ImTextureStatus_WantUpdates);
  registry_.Process(&list_);
  EXPECT_EQ(texture.Status, ImTextureStatus_OK);
  EXPECT_EQ(texture.GetTexID(), 1U);
}

TEST_F(TextureRegistryTest, DestroysTexturesOnceUnused) {
  ImTextureData& texture = Add(ImTextureFormat_RGBA32, 4, 4);
  registry_.Process(&list_);
  const ImTextureID id = texture.GetTexID();

  RequestDestroy(texture, 0);  // still drawn this frame
  registry_.Process(&list_);
  EXPECT_EQ(texture.Status, ImTextureStatus_WantDestroy);
  EXPECT_TRUE(registry_.Find(id));

  RequestDestroy(texture, 1);
  registry_.Process(&list_);
  EXPECT_EQ(texture.Status, ImTextureStatus_Destroyed);
  EXPECT_EQ(texture.GetTexID(), ImTextureID_Invalid);
  EXPECT_FALSE(registry_.Find(id));
}

TEST_F(TextureRegistryTest, NeverReusesIds) {
  ImTextureData& first = Add(ImTextureFormat_RGBA32, 4, 4);
  registry_.Process(&list_);
  RequestDestroy(first, 1);
  registry_.Process(&list_);
  const ImTextureData& second = Add(ImTextureFormat_RGBA32, 4, 4);
  registry_.Process(&list_);
  EXPECT_EQ(second.GetTexID(), 2U);
}

TEST_F(TextureRegistryTest, FindsNothingForUnknownIds) {
  Add(ImTextureFormat_RGBA32, 4, 4);
  registry_.Process(&list_);
  EXPECT_FALSE(registry_.Find(ImTextureID_Invalid));
  EXPECT_FALSE(registry_.Find(42));
}

TEST_F(TextureRegistryTest, IgnoresAMissingTextureList) {
  registry_.Process(nullptr);
  EXPECT_EQ(registry_.Size(), 0U);
}

TEST_F(TextureRegistryTest, DestroysUnsharedTexturesOnShutdown) {
  ImTextureData& own = Add(ImTextureFormat_RGBA32, 4, 4);
  ImTextureData& shared = Add(ImTextureFormat_RGBA32, 4, 4);
  shared.RefCount = 2;  // another context still uses this atlas
  registry_.Process(&list_);
  own.WantDestroyNextFrame = true;
  registry_.DestroyAll(list_);
  EXPECT_EQ(own.Status, ImTextureStatus_Destroyed);
  EXPECT_EQ(shared.Status, ImTextureStatus_OK);
  EXPECT_EQ(registry_.Size(), 0U);
}

TEST_F(TextureRegistryTest, CountsEveryChangeOfPixels) {
  ImTextureData& texture = Add(ImTextureFormat_RGBA32, 4, 2);
  const std::uint64_t start = registry_.Generation();
  registry_.Process(&list_);
  const std::uint64_t created = registry_.Generation();
  EXPECT_GT(created, start);
  registry_.Process(&list_);  // nothing pending
  EXPECT_EQ(registry_.Generation(), created);
  texture.SetStatus(ImTextureStatus_WantUpdates);
  registry_.Process(&list_);
  const std::uint64_t updated = registry_.Generation();
  EXPECT_GT(updated, created);
  RequestDestroy(texture, 1);
  registry_.Process(&list_);
  EXPECT_GT(registry_.Generation(), updated);
}

}  // namespace
}  // namespace dsb::render
