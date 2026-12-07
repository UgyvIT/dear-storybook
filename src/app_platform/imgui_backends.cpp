#include "imgui_backends.h"

#include <memory>

#include <imgui.h>

#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#include <imgui_internal.h>
#endif

#include "gl_context.h"

namespace dsb::app_platform {
namespace {

#ifdef __EMSCRIPTEN__
// Whether the browser runs on macOS or iOS: its platform reads "macOS", "MacIntel", "iPhone",
// "iPad" or "iPod" there.
EM_JS(int, PageRunsOnApple, (), {
  const platform = String((navigator.userAgentData && navigator.userAgentData.platform)
                          || navigator.platform || "")
                       .toLowerCase();
  return platform.startsWith("mac") || platform.startsWith("iphone") || platform.startsWith("ipad")
         || platform.startsWith("ipod");
});

// ImGui takes its Mac behaviour (Cmd for the shortcuts, Option for word moves) from __APPLE__,
// which a page is never built with, so on a Mac or an iPad Cmd+C did nothing. A page follows the
// system the browser runs on instead; ImGui chose its window-switching keys when the context
// was made, so they are chosen again.
void FollowTheBrowsersSystem(ImGuiIO& io) {
  io.ConfigMacOSXBehaviors = PageRunsOnApple() != 0;
  ImGuiContext& context = *ImGui::GetCurrentContext();
  const ImGuiKeyChord modifier = io.ConfigMacOSXBehaviors ? ImGuiMod_Super : ImGuiMod_Ctrl;
  context.ConfigNavWindowingKeyNext = modifier | ImGuiKey_Tab;
  context.ConfigNavWindowingKeyPrev = modifier | ImGuiMod_Shift | ImGuiKey_Tab;
}
#endif

void Configure(ImGuiIO& io) {
  io.IniFilename = nullptr;
  io.LogFilename = nullptr;
  io.ConfigFlags = static_cast<ImGuiConfigFlags>(static_cast<unsigned>(io.ConfigFlags)
                                                 | ImGuiConfigFlags_NavEnableKeyboard
                                                 | ImGuiConfigFlags_DockingEnable);
#ifdef __EMSCRIPTEN__
  FollowTheBrowsersSystem(io);
#endif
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
