// RunPlatformApp in the browser. A page must hand control back to the browser between frames,
// so the loop cannot run inside this call: the browser calls OnDisplayRefresh once per display
// refresh instead, and everything that callback works on lives on after RunPlatformApp returns.

#include <memory>
#include <string>
#include <utility>

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#include <imgui.h>
#include <imgui_internal.h>

#include <SDL3/SDL_clipboard.h>
#include <nlohmann/json.hpp>

#include "dsb/app_platform/run_platform_app.h"
#include "dsb/base/json.h"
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

// SDL's web backend keeps copied text inside the program: the page (cmake/web/shell.html) puts
// it on the system's clipboard as well.
EM_JS(void, CopyThroughPage, (const char* text), { Module.dsbCopy ?.(UTF8ToString(text)); });

void CopyText(ImGuiContext* /*context*/, const char* text) {
  SDL_SetClipboardText(text);  // for pasting inside the program, as before
  CopyThroughPage(text);
}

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
  ImGui::GetPlatformIO().Platform_SetClipboardTextFn = &CopyText;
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

// For the page's scripts (Module.dsbState() in cmake/web/shell.html): the client's state plus
// the frames drawn and the display's content scale, as one JSON object; an empty object while
// no workbench runs. The text stays valid until the next call.
extern "C" EMSCRIPTEN_KEEPALIVE const char* dsb_web_state() {
  using dsb::app_platform::RunningApp;
  static std::string text;
  dsb::Json state = dsb::Json::object();
  if (RunningApp() != nullptr) {
    const auto& app = *RunningApp();
    if (dsb::Expected<dsb::Json> client = dsb::ParseJson(app.client->StateJson());
        client && client->is_object()) {
      state = std::move(*client);
    }
    state["frames"] = app.loop->Frames();
    state["contentScale"] = app.shell.content_scale;
  }
  text = dsb::DumpJson(state);
  return text.c_str();
}

// The page's stand-in for a phone's on-screen keyboard (cmake/web/shell.html): a hidden text
// input that the page focuses when a tap asks for the keyboard, and whose typing it forwards.
// Keys that come with their own key events reach SDL directly; these carry the rest (predictive
// text, compositions, a backspace without a key event).

// Whether the tap the page is handling should open the keyboard: see
// PlatformClient::WantsKeyboard.
extern "C" EMSCRIPTEN_KEEPALIVE int dsb_web_keyboard_wanted() {
  using dsb::app_platform::RunningApp;
  return RunningApp() != nullptr && RunningApp()->client->WantsKeyboard() ? 1 : 0;
}

// Whether a text field still waits for typing: once it does not, the page lets the keyboard go.
extern "C" EMSCRIPTEN_KEEPALIVE int dsb_web_text_wanted() {
  using dsb::app_platform::RunningApp;
  return RunningApp() != nullptr && ImGui::GetIO().WantTextInput ? 1 : 0;
}

// Whether the workbench's own text field that has the keyboard takes several lines: pasted
// there, text keeps its line breaks. The page leaves any other paste to the browser, which
// turns them into spaces in its one-line input, as ImGui does in a one-line field.
extern "C" EMSCRIPTEN_KEEPALIVE int dsb_web_text_multiline() {
  using dsb::app_platform::RunningApp;
  if (RunningApp() == nullptr) {
    return 0;
  }
  const ImGuiInputTextState* field = ImGui::GetInputTextState(ImGui::GetActiveID());
  const auto multiline = static_cast<unsigned>(ImGuiInputTextFlags_Multiline);
  return field != nullptr && (static_cast<unsigned>(field->Flags) & multiline) != 0U ? 1 : 0;
}

// Lets go of Ctrl and Cmd before a paste types its text: ImGui drops typed characters while
// either is held, and the paste key holds one still (Ctrl+V, Cmd+V on a Mac). The keyboard's
// next key event reports them as they are again.
extern "C" EMSCRIPTEN_KEEPALIVE void dsb_web_release_ctrl_and_cmd() {
  using dsb::app_platform::RunningApp;
  if (RunningApp() != nullptr) {
    ImGuiIO& io = ImGui::GetIO();
    io.AddKeyEvent(ImGuiMod_Ctrl, false);
    io.AddKeyEvent(ImGuiMod_Super, false);  // a Mac's Cmd, as SDL names it
  }
}

// Types the character `codepoint`.
extern "C" EMSCRIPTEN_KEEPALIVE void dsb_web_type(unsigned int codepoint) {
  using dsb::app_platform::RunningApp;
  if (RunningApp() != nullptr) {
    ImGui::GetIO().AddInputCharacter(codepoint);
    RunningApp()->loop->Wake();
  }
}

// Presses and releases Backspace.
extern "C" EMSCRIPTEN_KEEPALIVE void dsb_web_backspace() {
  using dsb::app_platform::RunningApp;
  if (RunningApp() != nullptr) {
    ImGuiIO& io = ImGui::GetIO();
    io.AddKeyEvent(ImGuiKey_Backspace, true);
    io.AddKeyEvent(ImGuiKey_Backspace, false);
    RunningApp()->loop->Wake();
  }
}
