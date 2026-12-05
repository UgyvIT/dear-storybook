#include "dsb/app_ui/workbench_screenshot.h"

#include <cmath>
#include <cstdint>
#include <format>
#include <utility>

#include <imgui.h>

#include "dsb/render/software_renderer.h"

#include "theme/tokens.h"
#include "workbench_ui.h"

namespace dsb::app_ui {
namespace {

constexpr int kMaxSide = 8192;
constexpr float kMinScale = 0.5F;
constexpr float kMaxScale = 4.0F;

// A fresh ImGui context for the scope, with the caller's context restored afterwards.
class ContextScope {
 public:
  ContextScope() : previous_(ImGui::GetCurrentContext()), context_(ImGui::CreateContext()) {
    ImGui::SetCurrentContext(context_);
  }
  ContextScope(const ContextScope&) = delete;
  ContextScope& operator=(const ContextScope&) = delete;
  ContextScope(ContextScope&&) = delete;
  ContextScope& operator=(ContextScope&&) = delete;
  ~ContextScope() {
    ImGui::DestroyContext(context_);
    ImGui::SetCurrentContext(previous_);
  }

 private:
  ImGuiContext* previous_;
  ImGuiContext* context_;
};

// The software renderer as the context's backend for the scope.
class RendererScope {
 public:
  RendererScope() { renderer_.SetupBackend(ImGui::GetIO(), ImGui::GetPlatformIO()); }
  RendererScope(const RendererScope&) = delete;
  RendererScope& operator=(const RendererScope&) = delete;
  RendererScope(RendererScope&&) = delete;
  RendererScope& operator=(RendererScope&&) = delete;
  ~RendererScope() { renderer_.Shutdown(ImGui::GetIO(), ImGui::GetPlatformIO()); }

  [[nodiscard]] render::SoftwareRenderer& Get() noexcept { return renderer_; }

 private:
  render::SoftwareRenderer renderer_;
};

std::uint8_t ToByte(float channel) {
  return static_cast<std::uint8_t>(std::lround(channel * 255.0F));
}

Expected<void> Validate(const ScreenshotOptions& options) {
  const WindowSize& size = options.size;
  if (size.width < 1 || size.height < 1 || size.width > kMaxSide || size.height > kMaxSide) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = std::format("The screenshot size {} x {} is outside 1 x 1 "
                                                   "to {} x {}",
                                                   size.width, size.height, kMaxSide, kMaxSide)});
  }
  // Written so that NaN fails it too.
  const bool scale_in_range = options.scale >= kMinScale && options.scale <= kMaxScale;
  if (!scale_in_range) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = std::format("The scale {} is outside {} to {}",
                                                   options.scale, kMinScale, kMaxScale)});
  }
  if (options.frames < 1) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = "A screenshot needs at least one frame"});
  }
  return {};
}

// Runs the workbench in the current context and draws its last frame.
Image Capture(const services::WorkbenchService& service, const ScreenshotOptions& options,
              render::SoftwareRenderer& renderer) {
  WorkbenchOptions workbench = options.workbench;
  workbench.deterministic = true;
  workbench.settings_dir.clear();
  WorkbenchUi ui(service, std::move(workbench));
  ui.State().chrome_theme = options.light ? ChromeTheme::kLight : ChromeTheme::kDark;
  ui.Setup(options.scale);
  Image scratch;
  for (int frame = 0; frame < options.frames; ++frame) {
    ImGui::NewFrame();
    ui.Frame();
    ImGui::Render();
    renderer.Render(*ImGui::GetDrawData(), scratch);  // acknowledges textures, as a backend does
  }
  const ImVec4& app = PaletteOf(ui.State().chrome_theme).bg_app;
  Image image(options.size.width, options.size.height,
              Rgba8{.r = ToByte(app.x), .g = ToByte(app.y), .b = ToByte(app.z), .a = 255});
  renderer.Render(*ImGui::GetDrawData(), image);
  return image;
}

}  // namespace

Expected<Image> RenderWorkbenchScreenshot(const services::WorkbenchService& service,
                                          const ScreenshotOptions& options) {
  if (Expected<void> valid = Validate(options); !valid) {
    return Unexpected(std::move(valid).error());
  }
  const ContextScope context;
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.LogFilename = nullptr;
  io.DisplaySize =
      ImVec2(static_cast<float>(options.size.width), static_cast<float>(options.size.height));
  io.DeltaTime = 1.0F / 60.0F;
  io.ConfigInputTextCursorBlink = false;
  RendererScope renderer;
  return Capture(service, options, renderer.Get());
}

}  // namespace dsb::app_ui
