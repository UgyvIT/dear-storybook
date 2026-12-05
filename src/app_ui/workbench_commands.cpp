#include "workbench_commands.h"

#include "dsb/assets/icons_lucide.h"

#include "shortcuts.h"

namespace dsb::app_ui {
namespace {

void RegisterZoomCommands(CommandRegistry& registry, const CommandTargets& targets,
                          const std::function<bool()>& has_story) {
  AppState* state = targets.state;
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
  registry.Add({.id = "canvas.fit",
                .title = "Fit to canvas",
                .icon = icons::kMaximize,
                .shortcut = shortcut::kZoomFit,
                .enabled = has_story,
                .run = [state] { CanvasPanel::Fit(*state); }});
}

void RegisterStoryCommands(CommandRegistry& registry, const CommandTargets& targets,
                           const std::function<bool()>& has_story) {
  StoryHost* story = targets.story;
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

}  // namespace

void RegisterWorkbenchCommands(CommandRegistry& registry, const CommandTargets& targets) {
  const StoryHost* story = targets.story;
  const std::function<bool()> has_story = [story] { return story->Session() != nullptr; };
  RegisterZoomCommands(registry, targets, has_story);
  RegisterStoryCommands(registry, targets, has_story);
  AppState* state = targets.state;
  registry.Add({.id = "workbench.toggle-theme",
                .title = "Switch workbench theme",
                .icon = icons::kSunMoon,
                .run = [state] {
                  state->chrome_theme = state->chrome_theme == ChromeTheme::kDark
                                            ? ChromeTheme::kLight
                                            : ChromeTheme::kDark;
                }});
}

}  // namespace dsb::app_ui
