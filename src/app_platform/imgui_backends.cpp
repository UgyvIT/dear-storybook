#include "imgui_backends.h"

#include <imgui.h>

#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

#include "gl_context.h"

namespace dsb::app_platform {
namespace {

void Configure(ImGuiIO& io) {
  io.IniFilename = nullptr;
  io.LogFilename = nullptr;
  io.ConfigFlags = static_cast<ImGuiConfigFlags>(static_cast<unsigned>(io.ConfigFlags)
                                                 | ImGuiConfigFlags_NavEnableKeyboard
                                                 | ImGuiConfigFlags_DockingEnable);
}

}  // namespace

ImGuiBackends::ImGuiBackends()
    : previous_(ImGui::GetCurrentContext()), context_(ImGui::CreateContext()) {
  ImGui::SetCurrentContext(context_);
  Configure(ImGui::GetIO());
}

Expected<std::unique_ptr<ImGuiBackends>> ImGuiBackends::Create(SDL_Window& window,
                                                               SDL_GLContextState& gl_context) {
  auto backends = std::unique_ptr<ImGuiBackends>(new ImGuiBackends());
  backends->platform_initialized_ = ImGui_ImplSDL3_InitForOpenGL(&window, &gl_context);
  if (!backends->platform_initialized_) {
    return MakeError(ErrorCode::kInternal, "Dear ImGui's SDL3 backend could not be initialized");
  }
  backends->renderer_initialized_ = ImGui_ImplOpenGL3_Init(kGlslVersion);
  if (!backends->renderer_initialized_) {
    return MakeError(ErrorCode::kUnsupported,
                     "Dear ImGui's OpenGL 3 backend could not be initialized (OpenGL functions "
                     "missing)");
  }
  if ((static_cast<unsigned>(ImGui::GetIO().BackendFlags) & ImGuiBackendFlags_RendererHasTextures)
      == 0U) {
    return MakeError(ErrorCode::kInternal, "Dear ImGui's OpenGL 3 backend lacks dynamic textures");
  }
  return backends;
}

ImGuiBackends::~ImGuiBackends() {
  if (renderer_initialized_) {
    ImGui_ImplOpenGL3_Shutdown();
  }
  if (platform_initialized_) {
    ImGui_ImplSDL3_Shutdown();
  }
  ImGui::DestroyContext(context_);
  ImGui::SetCurrentContext(previous_);
}

void ImGuiBackends::NewFrame() {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplSDL3_NewFrame();
  ImGui::NewFrame();
}

void ImGuiBackends::Render() {
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

}  // namespace dsb::app_platform
