// LaunchWorkbench for builds with the SDL3 + OpenGL shell (DSB_BUILD_GUI).

#include <format>

#include "dsb/app_platform/platform_client.h"
#include "dsb/app_platform/run_platform_app.h"

#include "gui_launcher.h"

namespace dsb::cli {
namespace {

// The shell's view of the workbench.
class WorkbenchClient final : public app_platform::PlatformClient {
 public:
  explicit WorkbenchClient(app_ui::Workbench& workbench) : workbench_(&workbench) {}

  void Setup(float content_scale) override { workbench_->Setup(content_scale); }
  void Frame() override { workbench_->Frame(); }
  [[nodiscard]] bool WantsContinuousFrames() const override {
    return workbench_->WantsContinuousFrames();
  }
  void Shutdown() override { workbench_->Shutdown(); }

 private:
  app_ui::Workbench* workbench_;
};

}  // namespace

bool HasWindow() noexcept {
  return true;
}

Expected<int> LaunchWorkbench(const services::WorkbenchService& service,
                              const app_ui::WorkbenchOptions& options, int quit_after_frames) {
  const std::string title = options.program.empty()
                                ? std::string("DearStorybook")
                                : std::format("{} — DearStorybook", options.program);
  app_ui::Workbench workbench(service, options);
  WorkbenchClient client(workbench);
  app_platform::WindowOptions window{.title = title, .quit_after_frames = quit_after_frames};
  if (const app_ui::WindowSize saved = workbench.SavedWindowSize(); saved.width > 0) {
    window.width = saved.width;
    window.height = saved.height;
  }
  return app_platform::RunPlatformApp(client, window);
}

}  // namespace dsb::cli
