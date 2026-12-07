#include "support/imgui_fixture.h"

#include <functional>
#include <stdexcept>

namespace dsb::testing {

ImGuiFixture::ImGuiFixture(int width, int height)
    : previous_(ImGui::GetCurrentContext()),
      context_(ImGui::CreateContext()),
      width_(width),
      height_(height) {
  ImGui::SetCurrentContext(context_);
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.LogFilename = nullptr;
  io.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));
  io.DeltaTime = 1.0F / 60.0F;
  io.ConfigInputTextCursorBlink = false;
  // No test starts a program: a click on a link would run ImGui's default handler (xdg-open).
  // Tests of links install their own.
  ImGui::GetPlatformIO().Platform_OpenInShellFn = nullptr;
  // Nor touches the system's clipboard, which is Dear ImGui's default on Windows: copy and paste
  // stay in the test.
  ImGui::GetPlatformIO().Platform_ClipboardUserData = &clipboard_;
  ImGui::GetPlatformIO().Platform_GetClipboardTextFn = [](ImGuiContext* /*context*/) {
    return static_cast<const std::string*>(ImGui::GetPlatformIO().Platform_ClipboardUserData)
        ->c_str();
  };
  ImGui::GetPlatformIO().Platform_SetClipboardTextFn = [](ImGuiContext* /*context*/,
                                                          const char* text) {
    *static_cast<std::string*>(ImGui::GetPlatformIO().Platform_ClipboardUserData) = text;
  };
  renderer_.SetupBackend(io, ImGui::GetPlatformIO());
}

ImGuiFixture::~ImGuiFixture() {
  ImGui::SetCurrentContext(context_);
  renderer_.Shutdown(ImGui::GetIO(), ImGui::GetPlatformIO());
  ImGui::DestroyContext(context_);
  ImGui::SetCurrentContext(previous_);
}

void ImGuiFixture::Frames(const std::function<void()>& draw, int frames) {
  ImGui::SetCurrentContext(context_);
  for (int frame = 0; frame < frames; ++frame) {
    ImGui::NewFrame();
    draw();
    ImGui::Render();
    // Acknowledge textures as a real backend does every frame; the image is discarded.
    Image scratch;
    renderer_.Render(*ImGui::GetDrawData(), scratch);
  }
}

Image ImGuiFixture::Render(Rgba8 background, render::RenderStats* stats) {
  Image image(width_, height_, background);
  renderer_.Render(DrawData(), image, stats);
  return image;
}

ImDrawData& ImGuiFixture::DrawData() const {
  ImGui::SetCurrentContext(context_);
  ImDrawData* draw_data = ImGui::GetDrawData();
  if (draw_data == nullptr) {
    throw std::logic_error("ImGuiFixture: no frame has been rendered yet");
  }
  return *draw_data;
}

ImGuiContext& ImGuiFixture::Context() const {
  ImGui::SetCurrentContext(context_);
  return *context_;
}

ImGuiIO& ImGuiFixture::IO() const {
  ImGui::SetCurrentContext(context_);
  return ImGui::GetIO();
}

}  // namespace dsb::testing
