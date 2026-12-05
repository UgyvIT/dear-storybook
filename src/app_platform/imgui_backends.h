#pragma once

#include <memory>

#include "dsb/base/expected.h"

struct ImGuiContext;
struct SDL_Window;
struct SDL_GLContextState;

namespace dsb::app_platform {

/// The shell's Dear ImGui context with the SDL3 platform backend and the OpenGL 3 renderer
/// backend, current for the lifetime of the object. Configured for the workbench: docking on,
/// multi-viewports off, no imgui.ini (the application saves its layout itself), and a renderer
/// that supports dynamic textures (ImGuiBackendFlags_RendererHasTextures), which the canvas
/// relies on to stream story images through user textures.
class ImGuiBackends {
 public:
  /// Creates the context and initializes both backends on `window` and `gl_context`, which
  /// must be current and must outlive the object.
  [[nodiscard]] static Expected<std::unique_ptr<ImGuiBackends>> Create(
      SDL_Window& window, SDL_GLContextState& gl_context);

  ImGuiBackends(const ImGuiBackends&) = delete;
  ImGuiBackends& operator=(const ImGuiBackends&) = delete;
  ImGuiBackends(ImGuiBackends&&) = delete;
  ImGuiBackends& operator=(ImGuiBackends&&) = delete;
  /// Shuts the backends down (the renderer destroys the textures still registered), destroys
  /// the context and makes the previously current context current again.
  ~ImGuiBackends();

  /// Starts a frame: both backends, then ImGui::NewFrame().
  static void NewFrame();
  /// Ends the frame with ImGui::Render() and draws it into the current framebuffer, applying the
  /// texture requests of the frame (creations, updates, destructions) first.
  static void Render();

 private:
  ImGuiBackends();

  ImGuiContext* previous_;
  ImGuiContext* context_;
  bool platform_initialized_ = false;
  bool renderer_initialized_ = false;
};

}  // namespace dsb::app_platform
