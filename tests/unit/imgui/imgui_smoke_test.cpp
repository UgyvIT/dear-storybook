#include <cstring>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

namespace dsb {
namespace {

// A fresh ImGui context for one test; restores whatever context was current before.
class ScopedContext {
 public:
  ScopedContext() : previous_(ImGui::GetCurrentContext()), context_(ImGui::CreateContext()) {
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.DisplaySize = ImVec2(320.0F, 240.0F);
    io.DeltaTime = 1.0F / 60.0F;
    // ImGui flags are plain ints.
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;   // NOLINT(bugprone-signed-bitwise)
    io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;  // NOLINT(bugprone-signed-bitwise)
  }
  ScopedContext(const ScopedContext&) = delete;
  ScopedContext& operator=(const ScopedContext&) = delete;
  ScopedContext(ScopedContext&&) = delete;
  ScopedContext& operator=(ScopedContext&&) = delete;
  ~ScopedContext() {
    ImGui::DestroyContext(context_);
    ImGui::SetCurrentContext(previous_);
  }

 private:
  ImGuiContext* previous_;
  ImGuiContext* context_;
};

// Acknowledges texture requests the way a renderer backend would.
void AcceptTextures(const ImDrawData& draw_data) {
  if (draw_data.Textures == nullptr) {
    return;
  }
  for (ImTextureData* texture : *draw_data.Textures) {
    if (texture->Status == ImTextureStatus_WantCreate) {
      texture->SetTexID(static_cast<ImTextureID>(1));
      texture->SetStatus(ImTextureStatus_OK);
    } else if (texture->Status == ImTextureStatus_WantUpdates) {
      texture->SetStatus(ImTextureStatus_OK);
    } else if (texture->Status == ImTextureStatus_WantDestroy) {
      texture->SetTexID(ImTextureID_Invalid);
      texture->SetStatus(ImTextureStatus_Destroyed);
    }
  }
}

// Draws a small window with a button, a slider and a circle; returns the last frame's draw data.
ImDrawData* DrawSampleFrames(int frames) {
  for (int frame = 0; frame < frames; ++frame) {
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(10.0F, 10.0F));
    ImGui::Begin("Smoke", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::Button("Press");
    static float value = 0.5F;
    ImGui::SliderFloat("Value", &value, 0.001F, 1000.0F, "%.3f", ImGuiSliderFlags_Logarithmic);
    ImGui::GetWindowDrawList()->AddCircle(ImGui::GetCursorScreenPos(), 20.0F, IM_COL32_WHITE);
    ImGui::End();
    ImGui::Render();
    AcceptTextures(*ImGui::GetDrawData());
  }
  return ImGui::GetDrawData();
}

std::vector<ImDrawVert> CollectVertices(const ImDrawData& draw_data) {
  std::vector<ImDrawVert> vertices;
  for (const ImDrawList* list : draw_data.CmdLists) {
    vertices.insert(vertices.end(), list->VtxBuffer.begin(), list->VtxBuffer.end());
  }
  return vertices;
}

TEST(DearImGui, IsThePinnedDockingRelease) {
  EXPECT_EQ(IMGUI_VERSION_NUM, 19310);
#ifndef IMGUI_HAS_DOCK
  ADD_FAILURE() << "DearStorybook needs the docking branch";
#endif
}

TEST(DearImGui, UsesTheDeterministicConfiguration) {
#ifdef DSB_IMGUI_CONFIG
  EXPECT_EQ(ImSin(1.0F), det::Sin(1.0F));
  EXPECT_EQ(ImAtan2(1.0F, 2.0F), det::Atan2(1.0F, 2.0F));
  EXPECT_EQ(ImRsqrt(4.0F), 0.5F);  // exact, unlike the SSE approximation
#else
  GTEST_SKIP() << "built with DSB_DETERMINISTIC_IMGUI=OFF";
#endif
}

TEST(DearImGui, RendersAFrameWithoutABackend) {
  const ScopedContext context;
  const ImDrawData* draw_data = DrawSampleFrames(2);
  ASSERT_NE(draw_data, nullptr);
  EXPECT_TRUE(draw_data->Valid);
  EXPECT_GE(draw_data->CmdLists.Size, 1);
  EXPECT_GT(draw_data->TotalVtxCount, 100);
}

TEST(DearImGui, EmitsIdenticalGeometryInFreshContexts) {
  std::vector<ImDrawVert> first;
  {
    const ScopedContext context;
    first = CollectVertices(*DrawSampleFrames(3));
  }
  std::vector<ImDrawVert> second;
  {
    const ScopedContext context;
    second = CollectVertices(*DrawSampleFrames(3));
  }
  ASSERT_EQ(first.size(), second.size());
  EXPECT_EQ(std::memcmp(first.data(), second.data(), first.size() * sizeof(ImDrawVert)), 0);
}

}  // namespace
}  // namespace dsb
