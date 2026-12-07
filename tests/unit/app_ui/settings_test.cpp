#include "settings.h"

#include <filesystem>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/file_io.h"

#include "support/temp_dir.h"

namespace dsb::app_ui {
namespace {

using Ids = std::vector<std::string>;
using Warnings = std::vector<std::string>;

Settings Customised() {
  Settings settings;
  settings.selected_story_id = "display-status-badge--warning";
  settings.mode = "light,compact,150";
  settings.chrome_theme = ChromeTheme::kLight;
  settings.ui_scale_percent = 125;
  settings.canvas = CanvasOptions{.zoom = 1.5F,
                                  .fit = false,
                                  .rulers = false,
                                  .grid = true,
                                  .frame = false,
                                  .pan = ImVec2(12.5F, -4.0F),
                                  .background = "transparent"};
  settings.favourites = {"layout-card--default", "display-status-badge--default"};
  settings.recents = {"display-status-badge--warning"};
  settings.window_width = 1440;
  settings.window_height = 900;
  return settings;
}

TEST(SettingsJson, RoundTripsEverythingButTheLayout) {
  const Settings saved = Customised();
  Warnings warnings;
  const Settings read = SettingsFromJson(SettingsToJson(saved), &warnings);
  EXPECT_EQ(read, saved);
  EXPECT_EQ(warnings, Warnings{});
}

TEST(SettingsJson, WritesReadableCamelCaseKeys) {
  const Json json = SettingsToJson(Customised());
  EXPECT_EQ(json.at("version"), 1);
  EXPECT_EQ(json.at("selectedStory"), "display-status-badge--warning");
  EXPECT_EQ(json.at("chromeTheme"), "light");
  EXPECT_EQ(json.at("uiScale"), 125);
  EXPECT_EQ(json.at("canvas").at("pan"), Json::array({12.5, -4.0}));
  EXPECT_EQ(json.at("window").at("width"), 1440);
  EXPECT_FALSE(json.contains("layout"));
}

TEST(SettingsJson, IgnoresUnknownKeysSilently) {
  const Json json = {{"mode", "dark"}, {"future", true}, {"canvas", {{"zoomMode", "smart"}}}};
  Warnings warnings;
  const Settings read = SettingsFromJson(json, &warnings);
  EXPECT_EQ(read.mode, "dark");
  EXPECT_EQ(warnings, Warnings{});
}

TEST(SettingsJson, KeepsDefaultsForDamagedMembersAndWarns) {
  const Json json = {
      {"selectedStory", "layout-card--default"},
      {"mode", 5},
      {"chromeTheme", "purple"},
      {"uiScale", 120},
      {"canvas", {{"zoom", "big"}, {"grid", "yes"}, {"pan", {1}}, {"rulers", false}}},
      {"favourites", "layout-card--default"},
      {"recents", {"layout-card--default", 7}},
      {"window", {{"width", -5}, {"height", 1e9}}},
  };
  Warnings warnings;
  const Settings read = SettingsFromJson(json, &warnings);

  Settings expected;
  expected.selected_story_id = "layout-card--default";
  expected.canvas.rulers = false;
  EXPECT_EQ(read, expected);
  EXPECT_EQ(warnings.size(), 10U);
}

TEST(SettingsJson, KeepsThePanWhenAComponentIsNoFloat) {
  for (const Json& pan :
       {Json::array({1e300, 2}), Json::array({2, -1e39}), Json::array({"1", 2})}) {
    Warnings warnings;
    const Settings read = SettingsFromJson({{"canvas", {{"pan", pan}}}}, &warnings);
    EXPECT_EQ(read.canvas.pan.x, Settings{}.canvas.pan.x) << pan;
    EXPECT_EQ(read.canvas.pan.y, Settings{}.canvas.pan.y) << pan;
    EXPECT_EQ(warnings.size(), 1U) << pan;
  }
}

TEST(SettingsJson, WarnsOnceForAnInterfaceSizeOutOfRange) {
  Warnings warnings;
  EXPECT_EQ(SettingsFromJson({{"uiScale", 500}}, &warnings).ui_scale_percent, kDefaultUiScale);
  EXPECT_EQ(warnings.size(), 1U);
}

TEST(SettingsJson, NamesTheDamagedMemberInTheWarning) {
  Warnings warnings;
  static_cast<void>(SettingsFromJson({{"canvas", {{"zoom", 99}}}}, &warnings));
  ASSERT_EQ(warnings.size(), 1U);
  EXPECT_NE(warnings[0].find("/canvas/zoom"), std::string::npos) << warnings[0];
  EXPECT_NE(warnings[0].find("settings.json"), std::string::npos) << warnings[0];
}

TEST(SettingsJson, FallsBackToDefaultsForAValueThatIsNoObject) {
  Warnings warnings;
  EXPECT_EQ(SettingsFromJson(Json::array({1, 2}), &warnings), Settings{});
  EXPECT_EQ(warnings.size(), 1U);
  EXPECT_EQ(SettingsFromJson({{"canvas", 3}, {"window", "big"}}, &warnings), Settings{});
  EXPECT_EQ(warnings.size(), 3U);
}

TEST(SettingsJson, WorksWithoutAWarningList) {
  EXPECT_EQ(SettingsFromJson({{"mode", 5}}), Settings{});
}

TEST(CaptureSettings, RoundTripsTheStateThroughApply) {
  const ModeSpace space;
  AppState state;
  state.selected_story_id = "layout-card--default";
  state.mode.theme = "light";
  state.mode.density = "compact";
  state.mode.scale_percent = 150;
  state.chrome_theme = ChromeTheme::kLight;
  state.ui_scale_percent = 110;
  state.canvas.grid = true;
  state.favourites = {"a"};
  state.recents = {"b", "a"};

  const Settings settings = CaptureSettings(state, space);
  EXPECT_EQ(settings.mode, "light,compact,150");

  AppState restored;
  Warnings warnings;
  ApplySettings(settings, space, restored, &warnings);
  EXPECT_EQ(restored.selected_story_id, state.selected_story_id);
  EXPECT_EQ(restored.mode, state.mode);
  EXPECT_EQ(restored.chrome_theme, state.chrome_theme);
  EXPECT_EQ(restored.ui_scale_percent, 110);
  EXPECT_EQ(restored.canvas, state.canvas);
  EXPECT_EQ(restored.favourites, state.favourites);
  EXPECT_EQ(restored.recents, state.recents);
  EXPECT_EQ(warnings, Warnings{});
}

TEST(ApplySettings, KeepsTheModeWhenTheSavedOneNoLongerParses) {
  AppState state;
  state.mode.theme = "light";
  Settings settings;
  settings.mode = "neon";
  Warnings warnings;
  ApplySettings(settings, ModeSpace{}, state, &warnings);
  EXPECT_EQ(state.mode.theme, "light");
  ASSERT_EQ(warnings.size(), 1U);
  EXPECT_NE(warnings[0].find("neon"), std::string::npos) << warnings[0];
}

TEST(ApplySettings, DropsDuplicatesAndCapsTheRecents) {
  Settings settings;
  settings.favourites = {"a", "b", "a", ""};
  for (int i = 0; i < 15; ++i) {
    settings.recents.push_back("story-" + std::to_string(i % 12));
  }
  AppState state;
  ApplySettings(settings, ModeSpace{}, state);
  EXPECT_EQ(state.favourites, (Ids{"a", "b"}));
  EXPECT_EQ(state.recents.size(), kMaxRecents);
  EXPECT_EQ(state.recents.front(), "story-0");
}

TEST(ApplySettings, KeepsTheBackgroundWhenTheSpaceLacksTheSavedOne) {
  Settings settings;
  settings.canvas.background = "plaid";
  settings.canvas.grid = true;
  AppState state;
  Warnings warnings;
  ApplySettings(settings, ModeSpace{}, state, &warnings);
  EXPECT_EQ(state.canvas.background, "surface");
  EXPECT_TRUE(state.canvas.grid);
  EXPECT_EQ(warnings.size(), 1U);
}

// Nothing saved, on a first start or in a file without a canvas: the background the workbench
// chose stays, and no saved one is warned about, though the host offers no "surface".
TEST(ApplySettings, KeepsTheBackgroundWhenNoneWasSaved) {
  AppState state;
  state.canvas.background = "light";
  Warnings warnings;
  ApplySettings(Settings{}, ModeSpace{.backgrounds = {"light", "dark"}}, state, &warnings);
  EXPECT_EQ(state.canvas.background, "light");
  EXPECT_TRUE(warnings.empty()) << warnings.front();
}

// A host may offer no backgrounds at all: the workbench then picks none, and a session given
// one the host does not offer would not open. What it saved then is none either.
TEST(ApplySettings, DropsASavedBackgroundWhenTheSpaceHasNone) {
  Settings settings;
  settings.canvas.background = "surface";
  AppState state;
  state.canvas.background.clear();  // as the workbench starts for such a host
  Warnings warnings;
  ApplySettings(settings, ModeSpace{.backgrounds = {}}, state, &warnings);
  EXPECT_EQ(state.canvas.background, "");
  ASSERT_EQ(warnings.size(), 1U);
  EXPECT_EQ(warnings.front(), "Ignoring the saved background 'surface'");

  warnings.clear();
  ApplySettings(CaptureSettings(state, ModeSpace{.backgrounds = {}}), ModeSpace{.backgrounds = {}},
                state, &warnings);
  EXPECT_EQ(state.canvas.background, "");
  EXPECT_TRUE(warnings.empty()) << warnings.front();
}

TEST(SaveSettings, WritesBothFilesThatLoadBack) {
  const testing::TempDir temp;
  const std::filesystem::path dir = temp.Path() / "config" / "demo";
  Settings saved = Customised();
  saved.layout_ini = "[Window][Canvas]\nPos=0,0\n";
  ASSERT_TRUE(SaveSettings(dir, saved).has_value());

  EXPECT_TRUE(std::filesystem::exists(dir / "settings.json"));
  EXPECT_EQ(ReadTextFile(dir / "layout.ini").value_or(std::string()), saved.layout_ini);
  Warnings warnings;
  EXPECT_EQ(LoadSettings(dir, &warnings), saved);
  EXPECT_EQ(warnings, Warnings{});
}

TEST(SaveSettings, FailsWithoutADirectory) {
  const Expected<void> saved = SaveSettings({}, Settings{});
  ASSERT_FALSE(saved.has_value());
  EXPECT_EQ(saved.error().code, ErrorCode::kFailedPrecondition);
}

TEST(LoadSettings, GivesDefaultsSilentlyWhenNothingWasSaved) {
  const testing::TempDir temp;
  Warnings warnings;
  EXPECT_EQ(LoadSettings(temp.Path() / "never-written", &warnings), Settings{});
  EXPECT_EQ(LoadSettings({}, &warnings), Settings{});
  EXPECT_EQ(warnings, Warnings{});
}

TEST(LoadSettings, SurvivesACorruptSettingsFile) {
  const testing::TempDir temp;
  ASSERT_TRUE(WriteFileAtomic(temp.Path() / "settings.json", "{\"mode\": \"li").has_value());
  ASSERT_TRUE(WriteFileAtomic(temp.Path() / "layout.ini", "[Docking]\n").has_value());
  Warnings warnings;
  const Settings loaded = LoadSettings(temp.Path(), &warnings);
  EXPECT_EQ(loaded.mode, "");
  EXPECT_EQ(loaded.layout_ini, "[Docking]\n");
  EXPECT_EQ(warnings.size(), 1U);
}

TEST(LoadSettings, SurvivesADirectoryWhereTheSettingsFileShouldBe) {
  const testing::TempDir temp;
  std::filesystem::create_directory(temp.Path() / "settings.json");
  Warnings warnings;
  EXPECT_EQ(LoadSettings(temp.Path(), &warnings), Settings{});
  ASSERT_EQ(warnings.size(), 1U);
  EXPECT_NE(warnings[0].find("settings.json"), std::string::npos) << warnings[0];
}

}  // namespace
}  // namespace dsb::app_ui
