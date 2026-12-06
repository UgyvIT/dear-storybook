// RunPlatformApp in the browser. A page must hand control back to the browser between frames,
// so the loop cannot run inside this call: the browser calls OnDisplayRefresh once per display
// refresh instead, and everything that callback works on lives on after RunPlatformApp returns.

#include <memory>
#include <utility>

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

#include "dsb/app_platform/run_platform_app.h"
#include "dsb/base/log.h"

#include "main_loop.h"
#include "shell.h"

namespace dsb::app_platform {
namespace {

// What the loop of this page runs on, from RunPlatformApp until the loop ends.
struct PageApp {
  std::unique_ptr<PlatformClient> owned_client;  // destroyed after the shell, as natively
  PlatformClient* client = nullptr;
  WindowOptions options;
  Shell shell;
  std::unique_ptr<MainLoop> loop;
};

// A page runs one workbench.
std::unique_ptr<PageApp>& RunningApp() {
  static std::unique_ptr<PageApp> app;
  return app;
}

// A hidden page may be closed next without any further call: the client saves now.
bool OnVisibilityChange(int /*event_type*/, const EmscriptenVisibilityChangeEvent* event,
                        void* /*unused*/) {
  if (event->hidden && RunningApp() != nullptr) {
    RunningApp()->client->Save();
  }
  return false;  // the browser's own handling goes on
}

void OnDisplayRefresh(void* /*unused*/) {
  PageApp& app = *RunningApp();
  if (app.loop->Refresh()) {
    return;
  }
  // The loop ended (the client quit, or the frame limit was reached): tear down as natively.
  emscripten_cancel_main_loop();
  emscripten_set_visibilitychange_callback(nullptr, false, nullptr);
  app.client->Shutdown();
  LogDebug("gui", "main loop ended after {} frames", app.loop->Frames());
  RunningApp().reset();
}

Expected<int> Start(std::unique_ptr<PlatformClient> owned_client, PlatformClient& client,
                    const WindowOptions& options) {
  if (RunningApp() != nullptr) {
    return MakeError(ErrorCode::kInternal, "The workbench already runs in this page");
  }
  auto app = std::make_unique<PageApp>();
  app->owned_client = std::move(owned_client);
  app->client = &client;
  app->options = options;
  if (auto opened = OpenShell(app->shell, app->options); !opened) {
    return Unexpected(std::move(opened).error());
  }
  client.Setup(app->shell.content_scale);
  ShowMainWindow(*app->shell.window);
  app->loop = std::make_unique<MainLoop>(*app->shell.window, client, app->options, app->shell.gl,
                                         app->shell.vsync);
  RunningApp() = std::move(app);
  emscripten_set_visibilitychange_callback(nullptr, false, &OnVisibilityChange);
  // 0 frames per second: at the display's rate (requestAnimationFrame). false: return now, so
  // that the callers' objects are destroyed normally.
  emscripten_set_main_loop_arg(&OnDisplayRefresh, nullptr, 0, false);
  return 0;
}

}  // namespace

Expected<int> RunPlatformApp(PlatformClient& client, const WindowOptions& options) {
  return Start(nullptr, client, options);
}

Expected<int> RunPlatformApp(std::unique_ptr<PlatformClient> client, const WindowOptions& options) {
  if (client == nullptr) {
    return MakeError(ErrorCode::kInvalidArgument, "RunPlatformApp needs a client");
  }
  PlatformClient& borrowed = *client;
  return Start(std::move(client), borrowed, options);
}

}  // namespace dsb::app_platform
