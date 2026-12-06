// RunPlatformApp where the shell drives its own loop: Windows, macOS, Linux.

#include <memory>
#include <utility>

#include "dsb/app_platform/run_platform_app.h"
#include "dsb/base/log.h"

#include "main_loop.h"
#include "shell.h"

namespace dsb::app_platform {

Expected<int> RunPlatformApp(PlatformClient& client, const WindowOptions& options) {
  Shell shell;
  if (auto opened = OpenShell(shell, options); !opened) {
    return Unexpected(std::move(opened).error());
  }
  client.Setup(shell.content_scale);
  ShowMainWindow(*shell.window);
  MainLoop loop(*shell.window, client, options, shell.gl, shell.vsync);
  const int frames = loop.Run();
  client.Shutdown();
  LogDebug("gui", "main loop ended after {} frames", frames);
  return 0;
}

Expected<int> RunPlatformApp(std::unique_ptr<PlatformClient> client, const WindowOptions& options) {
  if (client == nullptr) {
    return MakeError(ErrorCode::kInvalidArgument, "RunPlatformApp needs a client");
  }
  // Destroyed on return, after the shell, like a client the caller owns.
  return RunPlatformApp(*client, options);
}

}  // namespace dsb::app_platform
