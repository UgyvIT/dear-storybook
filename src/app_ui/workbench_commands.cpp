#include "workbench_commands.h"

#include <functional>
#include <string>
#include <string_view>

#include <imgui.h>

#include "dsb/assets/icons_lucide.h"

#include "shortcuts.h"
#include "workbench_view_commands.h"

namespace dsb::app_ui {
namespace {

void RegisterZoomCommands(CommandRegistry& registry, const CommandTargets& targets,
                          const std::function<bool()>& has_story) {
  AppState* state = targets.app->state;
  const CanvasPanel* canvas = targets.canvas;
  registry.Add({.id = "canvas.zoom-in",
                .title = "Zoom in",
                .icon = icons::kZoomIn,
                .shortcut = shortcut::kZoomIn,
                .repeat = true,
                .enabled = has_story,
                .run = [state, canvas] { canvas->ZoomIn(*state); }});
  registry.Add({.id = "canvas.zoom-out",
                .title = "Zoom out",
                .icon = icons::kZoomOut,
                .shortcut = shortcut::kZoomOut,
                .repeat = true,
                .enabled = has_story,
                .run = [state, canvas] { canvas->ZoomOut(*state); }});
  registry.Add({.id = "canvas.actual-size",
                .title = "Actual size",
                .icon = icons::kRatio,
                .shortcut = shortcut::kZoomActualSize,
                .enabled = has_story,
                .run = [state] { CanvasPanel::ActualSize(*state); }});
  registry.Add({.id = "canvas.toggle-grid",
                .title = "Toggle grid",
                .icon = icons::kGrid3X3,
                .shortcut = shortcut::kToggleGrid,
                .run = [state] { state->canvas.grid = !state->canvas.grid; }});
  registry.Add({.id = "canvas.toggle-rulers",
                .title = "Toggle rulers",
                .icon = icons::kRuler,
                .shortcut = shortcut::kToggleRulers,
                .run = [state] { state->canvas.rulers = !state->canvas.rulers; }});
  registry.Add({.id = "canvas.fit",
                .title = "Fit to canvas",
                .icon = icons::kMaximize,
                .shortcut = shortcut::kZoomFit,
                .enabled = has_story,
                .run = [state] { CanvasPanel::Fit(*state); }});
}

void RegisterStoryCommands(CommandRegistry& registry, const CommandTargets& targets,
                           const std::function<bool()>& has_story) {
  StoryHost* story = targets.app->story;
  registry.Add({.id = "story.restart",
                .title = "Restart story",
                .icon = icons::kRotateCw,
                .shortcut = shortcut::kRestartStory,
                .enabled = has_story,
                .run = [story] { story->Restart(); }});
  registry.Add({.id = "story.reset-args",
                .title = "Reset all props",
                .icon = icons::kUndo2,
                .shortcut = shortcut::kResetArgs,
                .enabled = has_story,
                .run = [story] { story->ResetArgs(); }});
}

// Moves the selection `step` stories through the tree as the sidebar shows it.
void StepStory(const AppContext& app, SidebarPanel& sidebar, int step) {
  const std::string_view story = sidebar.AdjacentStory(app, step);
  if (!story.empty() && story != app.state->selected_story_id) {
    app.state->selected_story_id = std::string(story);
  }
}

void RegisterSidebarCommands(CommandRegistry& registry, const CommandTargets& targets) {
  const AppContext* app = targets.app;
  SidebarPanel* sidebar = targets.sidebar;
  registry.Add({.id = "sidebar.search",
                .title = "Search stories",
                .icon = icons::kSearch,
                .shortcut = shortcut::kFocusSearch,
                .alternate_shortcut = shortcut::kFocusSearchAlternate,
                .run = [sidebar, app = targets.app] {
                  sidebar->RequestSearchFocus();
                  ShowPanel(*sidebar, *app->state);  // behind another tab, or another view
                }});
  registry.Add({.id = "sidebar.previous-story",
                .title = "Previous story",
                .icon = icons::kChevronUp,
                .shortcut = shortcut::kPreviousStory,
                .repeat = true,
                .run = [app, sidebar] { StepStory(*app, *sidebar, -1); }});
  registry.Add({.id = "sidebar.next-story",
                .title = "Next story",
                .icon = icons::kChevronDown,
                .shortcut = shortcut::kNextStory,
                .repeat = true,
                .run = [app, sidebar] { StepStory(*app, *sidebar, 1); }});
}

void RegisterInterfaceCommands(CommandRegistry& registry, AppState* state) {
  registry.Add(
      {.id = "workbench.larger-interface",
       .title = "Larger interface",
       .icon = icons::kAArrowUp,
       .shortcut = shortcut::kLargerInterface,
       .run = [state] { state->ui_scale_percent = LargerUiScale(state->ui_scale_percent); }});
  registry.Add(
      {.id = "workbench.smaller-interface",
       .title = "Smaller interface",
       .icon = icons::kAArrowDown,
       .shortcut = shortcut::kSmallerInterface,
       .run = [state] { state->ui_scale_percent = SmallerUiScale(state->ui_scale_percent); }});
  registry.Add({.id = "workbench.reset-interface",
                .title = "Reset interface size",
                .icon = icons::kType,
                .shortcut = shortcut::kResetInterface,
                .run = [state] { state->ui_scale_percent = kDefaultUiScale; }});
}

}  // namespace

void RegisterWorkbenchCommands(CommandRegistry& registry, const CommandTargets& targets) {
  const StoryHost* story = targets.app->story;
  const std::function<bool()> has_story = [story] { return story->Session() != nullptr; };
  RegisterZoomCommands(registry, targets, has_story);
  RegisterStoryCommands(registry, targets, has_story);
  RegisterSidebarCommands(registry, targets);
  AppState* state = targets.app->state;
  CommandPalette* palette = targets.palette;
  registry.Add({.id = std::string(kCommandPaletteId),
                .title = "Command palette",
                .icon = icons::kCommand,
                .shortcut = shortcut::kCommandPalette,
                .run = [palette] { palette->Toggle(); }});
  ShortcutOverlay* shortcuts = targets.shortcuts;
  registry.Add({.id = "workbench.shortcuts",
                .title = "Keyboard shortcuts",
                .icon = icons::kKeyboard,
                .shortcut = shortcut::kShortcutOverlay,
                .run = [shortcuts] { shortcuts->Toggle(); }});
  registry.Add({.id = std::string(kToggleThemeId),
                .title = "Switch workbench theme",
                .icon = icons::kSunMoon,
                .run = [state] {
                  state->chrome_theme = state->chrome_theme == ChromeTheme::kDark
                                            ? ChromeTheme::kLight
                                            : ChromeTheme::kDark;
                }});
  RegisterInterfaceCommands(registry, state);
}

}  // namespace dsb::app_ui
