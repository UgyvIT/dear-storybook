#include "capture_key.h"

#include <cstdint>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/image/image.h"

namespace dsb::harness {
namespace {

constexpr Rgba8 kSurface{.r = 20, .g = 22, .b = 28, .a = 255};
constexpr std::uint64_t kGeneration = 3;

// One draw list with a textured quad, in a frame of 64 x 32 at density 2.
class CaptureKeyTest : public ::testing::Test {
 protected:
  CaptureKeyTest() {
    list_.VtxBuffer.push_back(ImDrawVert{.pos = {1, 1}, .uv = {0, 0}, .col = IM_COL32_WHITE});
    list_.VtxBuffer.push_back(ImDrawVert{.pos = {9, 1}, .uv = {1, 0}, .col = IM_COL32_WHITE});
    list_.VtxBuffer.push_back(ImDrawVert{.pos = {9, 5}, .uv = {1, 1}, .col = IM_COL32_WHITE});
    list_.VtxBuffer.push_back(ImDrawVert{.pos = {1, 5}, .uv = {0, 1}, .col = IM_COL32_WHITE});
    for (const int index : {0, 1, 2, 0, 2, 3}) {
      list_.IdxBuffer.push_back(static_cast<ImDrawIdx>(index));
    }
    ImDrawCmd command;
    command.ClipRect = ImVec4(0, 0, 64, 32);
    command.TexRef = ImTextureRef(ImTextureID{1});
    command.ElemCount = 6;
    list_.CmdBuffer.push_back(command);
    data_.Valid = true;
    data_.CmdLists.push_back(&list_);
    data_.DisplaySize = ImVec2(64, 32);
    data_.FramebufferScale = ImVec2(2, 2);
  }

  [[nodiscard]] CaptureKey Key(Rgba8 background = kSurface,
                               std::uint64_t generation = kGeneration) const {
    CaptureKey key;
    key.Assign(data_, background, false, generation);
    return key;
  }

  ImDrawListSharedData shared_;
  ImDrawList list_{&shared_};
  ImDrawData data_;
};

TEST_F(CaptureKeyTest, IsTheSameForTheSameFrame) {
  EXPECT_EQ(Key(), Key());
}

TEST_F(CaptureKeyTest, ChangesWithAnyVertex) {
  const CaptureKey before = Key();
  list_.VtxBuffer[2].pos.x = 9.5F;
  EXPECT_NE(Key(), before);
  list_.VtxBuffer[2].pos.x = 9.0F;
  list_.VtxBuffer[1].col = IM_COL32(255, 255, 255, 254);
  EXPECT_NE(Key(), before);
}

TEST_F(CaptureKeyTest, ChangesWithTheCommands) {
  const CaptureKey before = Key();
  list_.CmdBuffer[0].ClipRect.z = 63;
  EXPECT_NE(Key(), before);
  list_.CmdBuffer[0].ClipRect.z = 64;
  list_.CmdBuffer[0].TexRef = ImTextureRef(ImTextureID{2});
  EXPECT_NE(Key(), before);
  list_.CmdBuffer[0].TexRef = ImTextureRef(ImTextureID{1});
  list_.IdxBuffer[5] = 1;
  EXPECT_NE(Key(), before);
}

TEST_F(CaptureKeyTest, ChangesWithTheView) {
  const CaptureKey before = Key();
  data_.DisplayPos = ImVec2(1, 0);
  EXPECT_NE(Key(), before);
  data_.DisplayPos = ImVec2(0, 0);
  data_.FramebufferScale = ImVec2(1, 1);
  EXPECT_NE(Key(), before);
}

TEST_F(CaptureKeyTest, ChangesWithTheBackgroundAndTheTextures) {
  EXPECT_NE(Key(Rgba8{.r = 21, .g = 22, .b = 28, .a = 255}), Key());
  EXPECT_NE(Key(kSurface, kGeneration + 1), Key());
  CaptureKey transparent;
  transparent.Assign(data_, kSurface, true, kGeneration);
  EXPECT_NE(transparent, Key());
}

TEST_F(CaptureKeyTest, MatchesNoFrameOnceCleared) {
  CaptureKey key = Key();
  key.Clear();
  EXPECT_NE(key, Key());
}

}  // namespace
}  // namespace dsb::harness
