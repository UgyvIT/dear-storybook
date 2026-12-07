#pragma once

#include <functional>
#include <string>

#include <imgui.h>

#include "dsb/image/image.h"
#include "dsb/render/software_renderer.h"

namespace dsb::testing {

/// A private Dear ImGui context drawn by the SoftwareRenderer, for tests that need real ImGui
/// output. Settings and logs never touch the disk, the display size and time step are fixed,
/// and the previously current context is restored on destruction.
class ImGuiFixture {
 public:
  explicit ImGuiFixture(int width = 320, int height = 240);
  ImGuiFixture(const ImGuiFixture&) = delete;
  ImGuiFixture& operator=(const ImGuiFixture&) = delete;
  ImGuiFixture(ImGuiFixture&&) = delete;
  ImGuiFixture& operator=(ImGuiFixture&&) = delete;
  ~ImGuiFixture();

  /// Runs `frames` frames, calling `draw` between NewFrame and Render in each.
  void Frames(const std::function<void()>& draw, int frames = 1);

  /// Draws the last frame over a `background`-filled image of the display size.
  [[nodiscard]] Image Render(Rgba8 background, render::RenderStats* stats = nullptr);

  /// The last frame's draw data, which tests may adjust before Render. Throws std::logic_error
  /// before the first frame.
  [[nodiscard]] ImDrawData& DrawData() const;

  [[nodiscard]] ImGuiIO& IO() const;
  /// The fixture's context, made current.
  [[nodiscard]] ImGuiContext& Context() const;
  [[nodiscard]] render::SoftwareRenderer& Renderer() { return renderer_; }

 private:
  ImGuiContext* previous_;
  ImGuiContext* context_;
  render::SoftwareRenderer renderer_;
  int width_;
  int height_;
  std::string clipboard_;  ///< The context's clipboard, in place of the system's.
};

}  // namespace dsb::testing
