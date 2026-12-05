#include "workbench_ui.h"

#include <utility>

#include <imgui.h>

#include "imgui_flags.h"
#include "shortcuts.h"
#include "status_bar.h"
#include "theme/apply_theme.h"
#include "theme/fonts.h"
#include "workbench_bars.h"
#include "workbench_commands.h"
#include "workbench_layout.h"
#include "workbench_toolbar.h"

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
    : service_(&service), options_(std::move(options)), space_(service.Modes()), story_(service) {
  state_.mode = options_.mode;
  state_.selected_story_id =
      options_.story.empty() ? FirstStory(service.Stories()) : options_.story;
  RegisterWorkbenchCommands(commands_, {.state = &state_, .story = &story_, .canvas = &canvas_});
}

void WorkbenchUi::Setup(float content_scale) {
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags = CombineFlags(io.ConfigFlags, ImGuiConfigFlags_DockingEnable,
                                ImGuiConfigFlags_NavEnableKeyboard);
  tokens_.fonts = LoadFonts(*io.Fonts);
  tokens_.scale = content_scale;
  tokens_.theme = state_.chrome_theme;
  ApplyChromeTheme();
}

void WorkbenchUi::ApplyChromeTheme() {
  tokens_.theme = state_.chrome_theme;
  tokens_.colors = &PaletteOf(state_.chrome_theme);
  ApplyTheme(tokens_, ImGui::GetStyle());
}

void WorkbenchUi::Frame() {
  if (tokens_.theme != state_.chrome_theme) {
    ApplyChromeTheme();
  }
  AppContext app{.state = &state_,
                 .service = service_,
                 .story = &story_,
                 .commands = &commands_,
                 .tokens = &tokens_};
  DrawBars(app);
  DrawPanels(app);
  if (!state_.canvas_has_input) {
    static_cast<void>(DispatchShortcuts(commands_));  // every key is the story's otherwise
  }
  SyncStory();
  story_.Tick(canvas_.TakeInput());
}

void WorkbenchUi::DrawBars(const AppContext& app) {
  if (BeginToolbar(tokens_)) {
    DrawWorkbenchToolbar(app, space_, options_.program);
  }
  EndToolbar();
  if (BeginStatusBar(tokens_)) {
    DrawStatusBar(app, !options_.deterministic);
  }
  EndStatusBar();
}

void WorkbenchUi::DrawPanels(AppContext& app) {
  if (BeginDockHost(tokens_)) {
    DrawDockSpace(tokens_, {.right = {&controls_}, .centre = {&canvas_}});
  }
  EndDockHost();
  for (Panel* panel : {static_cast<Panel*>(&canvas_), static_cast<Panel*>(&controls_)}) {
    if (BeginPanel(*panel)) {
      panel->Draw(app);
    }
    ImGui::End();
  }
}

WorkbenchUi::SessionLook WorkbenchUi::Look() const {
  return {.mode = state_.mode, .forced = state_.forced, .background = state_.canvas.background};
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

bool WorkbenchUi::WantsContinuousFrames() const {
  return story_.Session() != nullptr && !story_.Failure().has_value();
}

}  // namespace dsb::app_ui
