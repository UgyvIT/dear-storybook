#include "settings.h"

#include <algorithm>
#include <filesystem>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/core/mode_parser.h"

#include "settings_storage.h"

namespace dsb::app_ui {
namespace {

// The ids in order, each only at its first position: a hand-edited file may repeat one.
std::vector<std::string> Unique(const std::vector<std::string>& ids) {
  std::vector<std::string> unique;
  for (const std::string& id : ids) {
    if (!id.empty() && std::ranges::find(unique, id) == unique.end()) {
      unique.push_back(id);
    }
  }
  return unique;
}

void Warn(std::vector<std::string>* warnings, std::string message) {
  if (warnings != nullptr) {
    warnings->push_back(std::move(message));
  }
}

void ApplyMode(const Settings& settings, const ModeSpace& space, AppState& state,
               std::vector<std::string>* warnings) {
  if (settings.mode.empty()) {
    return;
  }
  Expected<Mode> mode = ParseMode(settings.mode, space);
  if (mode) {
    state.mode = std::move(*mode);
  } else {
    Warn(warnings,
         std::format("Ignoring the saved mode '{}': {}", settings.mode, mode.error().message));
  }
}

void ApplyCanvas(const Settings& settings, const ModeSpace& space, AppState& state,
                 std::vector<std::string>* warnings) {
  const std::string default_background = state.canvas.background;
  state.canvas = settings.canvas;
  state.canvas.zoom = ClampZoom(state.canvas.zoom);
  if (settings.canvas.background.empty()) {
    state.canvas.background = default_background;  // none was saved
  } else if (!space.backgrounds.empty()  // a host that offers none has no wrong one either
             && std::ranges::find(space.backgrounds, state.canvas.background)
                    == space.backgrounds.end()) {
    Warn(warnings, std::format("Ignoring the saved background '{}'", settings.canvas.background));
    state.canvas.background = default_background;
  }
}

}  // namespace

Settings CaptureSettings(const AppState& state, const ModeSpace& space) {
  return Settings{.selected_story_id = state.selected_story_id,
                  .mode = FormatMode(state.mode, space),
                  .chrome_theme = state.chrome_theme,
                  .ui_scale_percent = state.ui_scale_percent,
                  .canvas = state.canvas,
                  .favourites = state.favourites,
                  .recents = state.recents};
}

void ApplySettings(const Settings& settings, const ModeSpace& space, AppState& state,
                   std::vector<std::string>* warnings) {
  state.selected_story_id = settings.selected_story_id;
  ApplyMode(settings, space, state, warnings);
  ApplyCanvas(settings, space, state, warnings);
  state.chrome_theme = settings.chrome_theme;
  state.ui_scale_percent = settings.ui_scale_percent;
  state.favourites = Unique(settings.favourites);
  state.recents = Unique(settings.recents);
  if (state.recents.size() > kMaxRecents) {
    state.recents.resize(kMaxRecents);
  }
}

Settings LoadSettings(const std::filesystem::path& dir, std::vector<std::string>* warnings) {
  Settings settings;
  if (dir.empty()) {
    return settings;
  }
  if (const std::optional<std::string> text = ReadStoredText(dir / kSettingsFileName, warnings)) {
    const Expected<Json> json = ParseJson(*text);
    if (json) {
      settings = SettingsFromJson(*json, warnings);
    } else {
      Warn(warnings, std::format("{} is not valid JSON, using the defaults: {}", kSettingsFileName,
                                 json.error().message));
    }
  }
  if (std::optional<std::string> layout = ReadStoredText(dir / kLayoutFileName, warnings)) {
    settings.layout_ini = std::move(*layout);
  }
  return settings;
}

Expected<void> SaveSettings(const std::filesystem::path& dir, const Settings& settings) {
  if (dir.empty()) {
    return MakeError(ErrorCode::kFailedPrecondition,
                     "There is no settings directory: no home directory is known");
  }
  if (Expected<void> written =
          StoreText(dir / kSettingsFileName, DumpJsonPretty(SettingsToJson(settings)));
      !written) {
    return written;
  }
  return StoreText(dir / kLayoutFileName, settings.layout_ini);
}

}  // namespace dsb::app_ui
