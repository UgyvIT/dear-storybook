// LaunchWorkbench for builds with the SDL3 + OpenGL shell (DSB_BUILD_GUI).

#include <format>
#include <memory>
#include <string>
#include <utility>

#include "dsb/app_platform/platform_client.h"
#include "dsb/app_platform/run_platform_app.h"

#include "gui_launcher.h"

namespace dsb::cli {
namespace {

app_ui::TouchPoint::Phase ToPhase(app_platform::TouchEvent::Phase phase) {
  using From = app_platform::TouchEvent::Phase;
  using To = app_ui::TouchPoint::Phase;
  switch (phase) {
    case From::kDown:
      return To::kDown;
    case From::kMove:
      return To::kMove;
    case From::kUp:
      return To::kUp;
    case From::kCancel:
      return To::kCancel;
  }
  return To::kCancel;
}

app_ui::TouchPoint ToTouchPoint(const app_platform::TouchEvent& event) {
  return {.phase = ToPhase(event.phase),
          .finger = event.finger,
          .x = event.x,
          .y = event.y,
          .time = event.time};
}

// The shell's view of the workbench, which it owns together with the service the workbench
// reads, so that both live as long as the window: in the browser, longer than LaunchWorkbench.
class WorkbenchClient final : public app_platform::PlatformClient {
 public:
  WorkbenchClient(std::shared_ptr<const services::WorkbenchService> service,
                  app_ui::WorkbenchOptions options)
      : service_(std::move(service)), workbench_(*service_, std::move(options)) {}

  [[nodiscard]] const app_ui::Workbench& Get() const noexcept { return workbench_; }

  void Setup(float content_scale) override { workbench_.Setup(content_scale); }
  void Frame() override { workbench_.Frame(); }
  [[nodiscard]] bool WantsContinuousFrames() const override {
    return workbench_.WantsContinuousFrames();
  }
  void Save() override { workbench_.Save(); }
  [[nodiscard]] std::string StateJson() const override { return workbench_.StateJson(); }
  [[nodiscard]] bool Touch(const app_platform::TouchEvent& event) override {
    workbench_.Touch(ToTouchPoint(event));
    return true;  // the workbench makes taps, drags and scrolling of touches itself
  }
  [[nodiscard]] bool WantsKeyboard() const override { return workbench_.WantsKeyboard(); }
  void Shutdown() override { workbench_.Shutdown(); }

 private:
  std::shared_ptr<const services::WorkbenchService> service_;  // before the workbench using it
  app_ui::Workbench workbench_;
};

}  // namespace

bool HasWindow() noexcept {
  return true;
}

Expected<int> LaunchWorkbench(const std::shared_ptr<const services::WorkbenchService>& service,
                              const app_ui::WorkbenchOptions& options, int quit_after_frames) {
  const std::string title = options.program.empty()
                                ? std::string("DearStorybook")
                                : std::format("{} — DearStorybook", options.program);
  auto client = std::make_unique<WorkbenchClient>(service, options);
  app_platform::WindowOptions window{.title = title, .quit_after_frames = quit_after_frames};
  if (const app_ui::WindowSize saved = client->Get().SavedWindowSize(); saved.width > 0) {
    window.width = saved.width;
    window.height = saved.height;
  }
  return app_platform::RunPlatformApp(std::move(client), window);
}

}  // namespace dsb::cli
