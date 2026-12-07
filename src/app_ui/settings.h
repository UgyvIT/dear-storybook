#pragma once

// What survives a restart of the workbench: the story and mode on screen, the canvas view,
// favourites, recents, the window size and the dock layout. Reading is tolerant on purpose:
// a settings file is a convenience, so a corrupt or outdated one costs the user their
// preferences, never the start of the GUI.

#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/core/mode.h"

#include "app_state.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// The persisted part of the workbench's state.
struct Settings {
  std::string selected_story_id{};
  /// The story mode as FormatMode spells it; text rather than a Mode so that a mode the
  /// storybook no longer offers can be dropped when it is applied instead of when it is read.
  std::string mode{};
  ChromeTheme chrome_theme = ChromeTheme::kDark;
  int ui_scale_percent = kDefaultUiScale;  ///< One of kUiScaleSteps.
  /// An empty background is none saved: the workbench keeps the one it chose for the host.
  CanvasOptions canvas{.background = {}};
  std::vector<std::string> favourites{};
  std::vector<std::string> recents{};
  int window_width = 0;   ///< 0 lets the shell pick its default size.
  int window_height = 0;  ///< 0 lets the shell pick its default size.
  /// ImGui's ini text (SaveIniSettingsToMemory), stored as layout.ini beside settings.json so
  /// that ImGui's own format never has to be escaped into JSON.
  std::string layout_ini{};

  [[nodiscard]] bool operator==(const Settings&) const = default;
};

/// The file names inside the settings directory.
inline constexpr std::string_view kSettingsFileName = "settings.json";
inline constexpr std::string_view kLayoutFileName = "layout.ini";

/// settings.json's content: everything but the layout.
[[nodiscard]] Json SettingsToJson(const Settings& settings);

/// The inverse of SettingsToJson, tolerant of damage: unknown keys are ignored, and a member
/// of the wrong type or out of range keeps its default and adds a line to `warnings`.
[[nodiscard]] Settings SettingsFromJson(const Json& json,
                                        std::vector<std::string>* warnings = nullptr);

/// The persisted part of `state`, with its mode spelled for `space`.
[[nodiscard]] Settings CaptureSettings(const AppState& state, const ModeSpace& space);

/// Copies `settings` into `state`. A mode `space` cannot parse keeps the state's mode and adds
/// a warning; duplicate favourites and recents are dropped, and recents are capped at
/// kMaxRecents. The window size and layout are the shell's business and are not touched.
void ApplySettings(const Settings& settings, const ModeSpace& space, AppState& state,
                   std::vector<std::string>* warnings = nullptr);

/// Reads one environment variable; empty when it is not set. Injected so that tests never
/// see the real home directory.
using EnvironmentLookup = std::function<std::string(std::string_view name)>;

/// The operating systems with their own convention for per-user settings.
enum class SettingsPlatform { kLinux, kMacOs, kWindows };

/// The platform this binary was built for.
[[nodiscard]] SettingsPlatform CurrentSettingsPlatform() noexcept;

/// The per-user directory for the settings of the storybook called `storybook_name`:
///
/// - Linux: $XDG_CONFIG_HOME (or ~/.config)/dearstorybook/<name>
/// - macOS: ~/Library/Application Support/DearStorybook/<name>
/// - Windows: %APPDATA%\DearStorybook\<name>
///
/// The name is slugified into a safe file name. Empty when the environment names no home
/// directory, in which case the GUI runs without saving settings.
[[nodiscard]] std::filesystem::path SettingsDirectory(std::string_view storybook_name,
                                                      const EnvironmentLookup& environment,
                                                      SettingsPlatform platform);

/// SettingsDirectory for this platform and the real environment.
[[nodiscard]] std::filesystem::path SettingsDirectory(std::string_view storybook_name);

/// Reads settings.json and layout.ini from `dir` (in a web page, from the browser's storage, see
/// settings_storage.h). Missing files give defaults silently; an unreadable or corrupt file
/// gives defaults and a warning.
[[nodiscard]] Settings LoadSettings(const std::filesystem::path& dir,
                                    std::vector<std::string>* warnings = nullptr);

/// Writes settings.json and layout.ini into `dir`, creating it. Each file is replaced
/// atomically, so a crash while saving leaves the previous settings intact.
[[nodiscard]] Expected<void> SaveSettings(const std::filesystem::path& dir,
                                          const Settings& settings);

}  // namespace dsb::app_ui
