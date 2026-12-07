#include "dsb/render/software_renderer.h"

#include <gtest/gtest.h>
#include <imgui.h>

#include "support/image_matchers.h"
#include "support/imgui_fixture.h"

namespace dsb::render {
namespace {

using testing::HasPixel;
using testing::ImGuiFixture;

constexpr Rgba8 kBlack{0, 0, 0, 255};
constexpr Rgba8 kOrange{200, 100, 50, 255};

// An opaque 20x10 rectangle at (10, 10): integer corners, so it covers exactly 200 pixels.
void DrawRectangle() {
  ImGui::GetBackgroundDrawList()->AddRectFilled({10, 10}, {30, 20}, IM_COL32(200, 100, 50, 255));
}

int CountPixels(const Image& image, Rgba8 colour) {
  int count = 0;
  for (const Rgba8 pixel : image.Pixels()) {
    count += pixel == colour ? 1 : 0;
  }
  return count;
}

bool HasFlag(ImGuiBackendFlags flags, ImGuiBackendFlags flag) {
  return (static_cast<unsigned>(flags) & static_cast<unsigned>(flag)) != 0U;
}

void CustomCallback(const ImDrawList* /*list*/, const ImDrawCmd* /*command*/) {}

TEST(SoftwareRenderer, DeclaresItselfAsTheBackend) {
  ImGuiFixture imgui;
  const ImGuiIO& io = imgui.IO();
  EXPECT_STREQ(io.BackendRendererName, "dsb_software_renderer");
  EXPECT_NE(io.BackendRendererUserData, nullptr);
  EXPECT_TRUE(HasFlag(io.BackendFlags, ImGuiBackendFlags_RendererHasTextures));
  EXPECT_TRUE(HasFlag(io.BackendFlags, ImGuiBackendFlags_RendererHasVtxOffset));
  EXPECT_EQ(ImGui::GetPlatformIO().Renderer_TextureMaxWidth, kMaxImageExtent);
  EXPECT_NE(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
}

TEST(SoftwareRenderer, ShutdownRemovesTheBackend) {
  ImGuiFixture imgui;
  imgui.Frames([] { ImGui::Text("x"); });
  ImGuiIO& io = imgui.IO();
  imgui.Renderer().Shutdown(io, ImGui::GetPlatformIO());
  EXPECT_EQ(io.BackendRendererName, nullptr);
  EXPECT_EQ(io.BackendRendererUserData, nullptr);
  EXPECT_FALSE(HasFlag(io.BackendFlags, ImGuiBackendFlags_RendererHasTextures));
  imgui.Renderer().SetupBackend(io, ImGui::GetPlatformIO());  // the fixture shuts down again
}

// What SetupBackend set in the platform IO: the next backend sets its own.
TEST(SoftwareRenderer, ShutdownClearsTheRendererHandlers) {
  ImGuiFixture imgui;
  ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
  imgui.Renderer().Shutdown(imgui.IO(), platform);
  EXPECT_EQ(platform.DrawCallback_ResetRenderState, nullptr);
  EXPECT_EQ(platform.DrawCallback_SetSamplerFromTex, nullptr);
  EXPECT_EQ(platform.Renderer_TextureMaxWidth, 0);
  EXPECT_EQ(platform.Renderer_TextureMaxHeight, 0);
  imgui.Renderer().SetupBackend(imgui.IO(), platform);  // the fixture shuts down again
}

TEST(SoftwareRenderer, DrawsSolidRectanglesExactly) {
  ImGuiFixture imgui(64, 32);
  imgui.Frames(DrawRectangle);
  RenderStats stats;
  const Image image = imgui.Render(kBlack, &stats);
  EXPECT_EQ(CountPixels(image, kOrange), 200);
  EXPECT_THAT(image, HasPixel(10, 10, kOrange));
  EXPECT_THAT(image, HasPixel(29, 19, kOrange));
  EXPECT_THAT(image, HasPixel(30, 19, kBlack));
  EXPECT_EQ(stats.quads_fast_path, 1);  // both triangles at once
  EXPECT_EQ(stats.triangles, 0);
  EXPECT_EQ(stats.pixels_shaded, 200);
}

TEST(SoftwareRenderer, DrawsOtherShapesAsTriangles) {
  ImGuiFixture imgui(64, 32);
  imgui.Frames(
      [] { ImGui::GetBackgroundDrawList()->AddCircleFilled({16, 16}, 10.0F, IM_COL32_WHITE); });
  RenderStats stats;
  (void)imgui.Render(kBlack, &stats);
  EXPECT_GT(stats.triangles, 8);
  EXPECT_EQ(stats.quads_fast_path, 0);
}

TEST(SoftwareRenderer, SubtractsTheDisplayPosition) {
  ImGuiFixture imgui(64, 32);
  imgui.Frames(DrawRectangle);
  imgui.DrawData().DisplayPos = {-5, -3};
  const Image image = imgui.Render(kBlack);
  EXPECT_EQ(CountPixels(image, kOrange), 200);
  EXPECT_THAT(image, HasPixel(15, 13, kOrange));
  EXPECT_THAT(image, HasPixel(14, 13, kBlack));
}

TEST(SoftwareRenderer, AppliesTheFramebufferScale) {
  ImGuiFixture imgui(64, 48);
  imgui.Frames(DrawRectangle);
  imgui.DrawData().FramebufferScale = {2, 2};
  const Image image = imgui.Render(kBlack);
  EXPECT_EQ(CountPixels(image, kOrange), 800);
  EXPECT_THAT(image, HasPixel(20, 20, kOrange));
  EXPECT_THAT(image, HasPixel(59, 39, kOrange));
}

TEST(SoftwareRenderer, RendersTheSameFrameIdentically) {
  const auto draw = [] {
    ImGui::Begin("Window");
    ImGui::Text("Determinism");
    ImGui::Button("Again");
    ImGui::End();
  };
  ImGuiFixture first;
  first.Frames(draw, 2);
  ImGuiFixture second;
  second.Frames(draw, 2);
  const Image image = first.Render(kBlack);
  EXPECT_THAT(first.Render(kBlack), testing::ImageEq(image));
  EXPECT_THAT(second.Render(kBlack), testing::ImageEq(image));
}

// Every standard callback the OpenGL backend sets: a story may add any of them, and AddCallback
// asserts on one left unset.
TEST(SoftwareRenderer, SkipsUserCallbacksButNotStandardOnes) {
  ImGuiFixture imgui(64, 32);
  imgui.Frames([] {
    ImDrawList& draw = *ImGui::GetBackgroundDrawList();
    const ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
    draw.AddCallback(&CustomCallback, nullptr);
    draw.AddCallback(platform.DrawCallback_ResetRenderState, nullptr);
    draw.AddCallback(platform.DrawCallback_SetSamplerLinear, nullptr);
    draw.AddCallback(platform.DrawCallback_SetSamplerNearest, nullptr);
    draw.AddCallback(platform.DrawCallback_SetSamplerFromTex, nullptr);
    DrawRectangle();
  });
  RenderStats stats;
  const Image image = imgui.Render(kBlack, &stats);
  EXPECT_EQ(stats.skipped_callbacks, 1);
  EXPECT_EQ(CountPixels(image, kOrange), 200);  // drawing continues after callbacks
}

TEST(SoftwareRenderer, CountsTexturesItNeverCreated) {
  ImGuiFixture imgui(64, 32);
  imgui.Frames([] {
    ImGui::GetBackgroundDrawList()->AddImage(ImTextureRef(ImTextureID{999}), {0, 0}, {16, 16});
  });
  RenderStats stats;
  const Image image = imgui.Render(kBlack, &stats);
  EXPECT_EQ(stats.unknown_textures, 1);
  EXPECT_EQ(CountPixels(image, kBlack), 64 * 32);
}

TEST(SoftwareRenderer, RejectsCommandsOutsideTheirBuffers) {
  ImGuiFixture imgui(64, 32);
  imgui.Frames(DrawRectangle);
  ImDrawList list(ImGui::GetDrawListSharedData());
  list.VtxBuffer.resize(3);
  list.IdxBuffer.resize(3);
  list.IdxBuffer[2] = 7;  // no vertex 7
  ImDrawCmd past_end;
  past_end.ClipRect = {0, 0, 64, 32};
  past_end.IdxOffset = 2;
  past_end.ElemCount = 3;
  ImDrawCmd bad_index = past_end;
  bad_index.IdxOffset = 0;
  list.CmdBuffer.clear();
  list.CmdBuffer.push_back(past_end);
  list.CmdBuffer.push_back(bad_index);
  ImDrawData data;
  data.Valid = true;
  data.DisplaySize = {64, 32};
  data.FramebufferScale = {1, 1};
  data.CmdLists.push_back(&list);
  Image image(64, 32, kBlack);
  RenderStats stats;
  imgui.Renderer().Render(data, image, &stats);
  EXPECT_EQ(stats.malformed_commands, 2);
  EXPECT_EQ(stats.triangles, 0);
}

TEST(SoftwareRenderer, DrawsNothingForInvalidDrawData) {
  ImGuiFixture imgui(64, 32);
  imgui.Frames(DrawRectangle);
  ImDrawData invalid = imgui.DrawData();
  invalid.Valid = false;
  Image image(64, 32, kBlack);
  RenderStats stats;
  imgui.Renderer().Render(invalid, image, &stats);
  EXPECT_EQ(CountPixels(image, kBlack), 64 * 32);
  EXPECT_EQ(stats, RenderStats{});
}

}  // namespace
}  // namespace dsb::render
