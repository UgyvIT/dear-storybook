#include "workbench_ui.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/base/log.h"
#include "dsb/core/mode.h"

#include "imgui_flags.h"
#include "registration_banner.h"
#include "shortcuts.h"
#include "status_bar.h"
#include "theme/apply_theme.h"
#include "theme/fonts.h"
#include "workbench_bars.h"
#include "workbench_commands.h"
#include "workbench_layout.h"
#include "workbench_toolbar.h"
#include "workbench_view_commands.h"

namespace dsb::app_ui {
namespace {

std::string FirstStory(const Registry& registry) {
  for (const ComponentEntry* component : registry.Components()) {
    if (!component->stories.empty()) {
      return component->stories.front().id;
    }
  }
  return {};
}

}  // namespace

WorkbenchUi::WorkbenchUi(const services::WorkbenchService& service, WorkbenchOptions options)
    : options_(std::move(options)),
      space_(service.Modes()),
      story_(service),
      app_{.state = &state_,
           .service = &service,
           .story = &story_,
           .commands = &commands_,
           .tokens = &tokens_} {
  Restore();
  RegisterWorkbenchCommands(commands_, {.app = &app_,
                                        .canvas = &canvas_,
                                        .sidebar = &sidebar_,
                                        .palette = &palette_,
                                        .shortcuts = &shortcuts_});
  const DefaultLayout layout = Layout();
  RegisterViewCommands(commands_, {.centre = layout.centre,
                                   .right = layout.right,
                                   .actions = &actions_,
                                   .logs = &logs_,
                                   .story = &story_,
                                   .state = &state_});
}

// The host's defaults, then the saved settings, then what the command line asks for over them.
void WorkbenchUi::Restore() {
  const Registry& registry = app_.service->Stories();
  // Mode{} and the "surface" background may be values the host does not offer. A host that
  // offers no backgrounds gets none: each story then draws on its own decorator's.
  state_.mode = DefaultMode(space_);
  if (std::ranges::find(space_.backgrounds, state_.canvas.background) == space_.backgrounds.end()) {
    state_.canvas.background =
        space_.backgrounds.empty() ? std::string() : space_.backgrounds.front();
  }
  if (!options_.settings_dir.empty()) {
    std::vector<std::string> warnings;
    saved_ = LoadSettings(options_.settings_dir, &warnings);
    ApplySettings(saved_, space_, state_, &warnings);
    ForgetMissingStories(state_, registry);
    for (const std::string& warning : warnings) {
      LogWarn("settings", "{}", warning);
    }
  }
  if (options_.mode) {
    state_.mode = *options_.mode;
  }
  if (!options_.story.empty()) {
    state_.selected_story_id = options_.story;
  }
  if (state_.selected_story_id.empty()) {
    state_.selected_story_id = FirstStory(registry);
  }
}

void WorkbenchUi::Setup(float content_scale) {
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags = CombineFlags(io.ConfigFlags, ImGuiConfigFlags_DockingEnable,
                                ImGuiConfigFlags_NavEnableKeyboard);
  tokens_.fonts = LoadFonts(*io.Fonts);
  content_scale_ = content_scale;
  ApplyChromeTheme();
  if (!saved_.layout_ini.empty()) {
    ImGui::LoadIniSettingsFromMemory(saved_.layout_ini.data(), saved_.layout_ini.size());
    DockNewPanels(Layout());
  }
}

void WorkbenchUi::Save() {
  if (options_.settings_dir.empty()) {
    return;
  }
  Settings settings = CaptureSettings(state_, space_);
  settings.layout_ini = ImGui::SaveIniSettingsToMemory();
  const ImVec2 size = ImGui::GetMainViewport()->Size;
  // In the display's units: the interface size does not change the window.
  settings.window_width = static_cast<int>(std::lround(size.x / content_scale_));
  settings.window_height = static_cast<int>(std::lround(size.y / content_scale_));
  if (Expected<void> saved = SaveSettings(options_.settings_dir, settings); !saved) {
    LogWarn("settings", "Could not save the workbench settings: {}", saved.error().ToString());
    return;
  }
  saved_ = std::move(settings);
}

void WorkbenchUi::ApplyChromeTheme() {
  tokens_.theme = state_.chrome_theme;
  tokens_.colors = &PaletteOf(state_.chrome_theme);
  tokens_.scale = InterfaceScale(content_scale_, state_.ui_scale_percent);
  tokens_.touch = state_.touch;
  applied_ui_scale_ = state_.ui_scale_percent;
  ApplyTheme(tokens_, ImGui::GetStyle());
  // Two taps of a finger land further apart than two clicks of a mouse.
  ImGui::GetIO().MouseDoubleClickMaxDist =
      tokens_.Px(state_.touch ? kDoubleTapDistance : kDoubleClickDistance);
}

void WorkbenchUi::Frame() {
  touch_.Update(ImGui::GetIO());  // the fingers' mouse input, for the next frame
  state_.pinch = touch_.Pinch();
  // Fonts follow style.FontScaleDpi at their new size, so a larger interface stays sharp.
  if (tokens_.theme != state_.chrome_theme || applied_ui_scale_ != state_.ui_scale_percent
      || tokens_.touch != state_.touch) {
    ApplyChromeTheme();
  }
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const LayoutClass fitted =
      ClassifyLayout(ImVec2(display.x / tokens_.scale, display.y / tokens_.scale), state_.touch);
  // The on-screen keyboard takes height while a field waits for typing: a tablet held sideways
  // must not turn compact then, or the field would leave the screen and the keyboard close.
  if (!state_.touch || !ImGui::GetIO().WantTextInput) {
    state_.layout = fitted;
  }
  // An overlay that had the keyboard before this frame answers its own keys in it. A compact
  // sheet only while the compact layout draws it: left open when the layout turned wide, it
  // cannot close and must not keep the shortcuts off.
  const bool overlay_keys = palette_.HasKeyboard() || shortcuts_.HasKeyboard()
                            || (state_.layout == LayoutClass::kCompact && compact_.SheetOpen());
  DrawBars();
  state_.probe.reset();  // the canvas probes again if it draws; hidden, it shows no pixel
  state_.over_story = false;
  DrawPanels(DrawBanner());
  if (!canvas_.Shown()) {
    // Out of sight however it went, a compact view or a tab picked without a click on it: the
    // canvas takes no keys, and the workbench's shortcuts work again.
    state_.canvas_has_input = false;
  }
  controls_.DrawDialog(app_);
  palette_.Draw(app_);
  shortcuts_.Draw(app_);
  // A dialog in front, such as Save as story, holds the workbench still: no shortcut may open
  // another story or reset the args under it.
  const bool dialog = ImGui::GetTopMostAndVisiblePopupModal() != nullptr;
  if (!state_.canvas_has_input && !overlay_keys && !dialog) {
    static_cast<void>(DispatchShortcuts(commands_));  // every key is the story's otherwise
  }
  SyncStory();
  story_.Tick(canvas_.TakeInput());
  CanvasPanel::ApplyStoryRequests(app_);
  FollowPointer();  // after the frame: its widgets answered the input at the size it was aimed at
}

// A finger sizes the workbench for touch, but only once ImGui has applied all of its input:
// resized earlier, the workbench would move a tap's target from under it. A mouse that moves a
// while after the last finger lifted sizes it back (a browser moves its mouse right after a
// tap, too).
void WorkbenchUi::FollowPointer() {
  const ImGuiIO& io = ImGui::GetIO();
  if (touch_.Busy()) {
    last_touch_ = ImGui::GetTime();
    return;
  }
  const bool settled =
      !ImGui::IsAnyMouseDown() && ImGui::GetCurrentContext()->InputEventsQueue.empty();
  if (finger_ && settled) {
    finger_ = false;
    state_.touch = true;
    return;
  }
  const bool mouse_moved = io.MouseSource == ImGuiMouseSource_Mouse
                           && (io.MouseDelta.x != 0.0F || io.MouseDelta.y != 0.0F);
  if (state_.touch && mouse_moved && ImGui::GetTime() - last_touch_ > kTouchHysteresis) {
    state_.touch = false;
  }
}

void WorkbenchUi::DrawBars() {
  if (state_.layout == LayoutClass::kCompact) {
    if (BeginToolbar(tokens_, LayoutClass::kCompact)) {
      compact_.DrawTopBar(app_);
    }
    EndToolbar();
    return;  // the bottom bar takes the status bar's place
  }
  if (BeginToolbar(tokens_)) {
    DrawWorkbenchToolbar(app_, space_, options_.program);
  }
  EndToolbar();
  if (BeginStatusBar(tokens_)) {
    DrawStatusBar(app_, !options_.deterministic);
  }
  EndStatusBar();
}

float WorkbenchUi::DrawBanner() {
  const std::span<const Error> errors = app_.service->Stories().RegistrationErrors();
  if (errors.empty() || banner_dismissed_) {
    return 0.0F;
  }
  banner_dismissed_ = DrawRegistrationBanner(tokens_, errors, BelowToolbar(tokens_, state_.layout));
  return RegistrationBannerHeight(tokens_);
}

DefaultLayout WorkbenchUi::Layout() {
  return {.left = &sidebar_,
          .right = {&controls_, &actions_, &logs_},
          .centre = {&canvas_, &docs_, &code_}};
}

void WorkbenchUi::DrawPanels(float banner) {
  if (state_.layout == LayoutClass::kCompact) {
    // The dock space is left out, not changed: it comes back as it was when the window widens.
    compact_.Draw(app_, BelowToolbar(tokens_, state_.layout) + banner);
    return;
  }
  if (BeginDockHost(tokens_, banner)) {
    DrawDockSpace(tokens_, Layout());
  }
  EndDockHost();
  // In layout order: a dock node shows the window that joined it first.
  for (Panel* panel : std::initializer_list<Panel*>{&sidebar_, &canvas_, &docs_, &code_, &controls_,
                                                    &actions_, &logs_}) {
    if (BeginPanel(*panel)) {
      panel->Show(app_);
    }
    ImGui::End();
  }
}

void WorkbenchUi::SyncStory() {
  const SessionLook look = Look();
  if (state_.selected_story_id != opened_story_) {
    opened_story_ = state_.selected_story_id;
    opened_look_ = look;
    if (opened_story_.empty()) {
      story_.Close();
      return;
    }
    // The command line's props belong to the story it named, opened first.
    Json args = std::exchange(options_.args, Json::object());
    story_.Open({.story = opened_story_,
                 .mode = look.mode,
                 .forced = look.forced,
                 .background = look.background,
                 .args = std::move(args)});
    AddRecent(state_, opened_story_);
  } else if (look != opened_look_) {
    opened_look_ = look;
    story_.Reconfigure(look.mode, look.forced, look.background);
  }
}

bool WorkbenchUi::WantsKeyboard() const {
  // As of the frame just drawn: io.WantTextInput follows a frame later, and a quick tap can be
  // over by then.
  const bool waits = ImGui::GetCurrentContext()->WantTextInputNextFrame == 1;
  // A scroll or a pinch that began on a text field leaves it waiting for keys, but tapped
  // nothing.
  return waits && !touch_.Scrolling() && !touch_.TwoFingers();
}

bool WorkbenchUi::WantsContinuousFrames() const {
  const bool animates =
      canvas_.Shown() && story_.Session() != nullptr && !story_.Failure().has_value();
  return animates || docs_.Busy() || touch_.Busy();
}

}  // namespace dsb::app_ui
