#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "settings.h"

namespace dsb::app_ui {
namespace {

using std::filesystem::path;

// An environment holding only `variables`, so no test ever sees the real home directory.
EnvironmentLookup Environment(std::map<std::string, std::string, std::less<>> variables) {
  return [variables = std::move(variables)](std::string_view name) {
    const auto found = variables.find(name);
    return found == variables.end() ? std::string() : found->second;
  };
}

TEST(SettingsDirectory, FollowsXdgConfigHomeOnLinux) {
  const EnvironmentLookup environment =
      Environment({{"XDG_CONFIG_HOME", "/xdg"}, {"HOME", "/home/ada"}});
  EXPECT_EQ(SettingsDirectory("demo", environment, SettingsPlatform::kLinux),
            path("/xdg") / "dearstorybook" / "demo");
}

TEST(SettingsDirectory, FallsBackToDotConfigOnLinux) {
  const EnvironmentLookup environment = Environment({{"HOME", "/home/ada"}});
  EXPECT_EQ(SettingsDirectory("demo", environment, SettingsPlatform::kLinux),
            path("/home/ada") / ".config" / "dearstorybook" / "demo");
}

TEST(SettingsDirectory, IgnoresARelativeXdgConfigHome) {
  const EnvironmentLookup environment =
      Environment({{"XDG_CONFIG_HOME", "config"}, {"HOME", "/home/ada"}});
  EXPECT_EQ(SettingsDirectory("demo", environment, SettingsPlatform::kLinux),
            path("/home/ada") / ".config" / "dearstorybook" / "demo");
}

TEST(SettingsDirectory, UsesApplicationSupportOnMacOs) {
  const EnvironmentLookup environment = Environment({{"HOME", "/Users/ada"}});
  EXPECT_EQ(SettingsDirectory("demo", environment, SettingsPlatform::kMacOs),
            path("/Users/ada") / "Library" / "Application Support" / "DearStorybook" / "demo");
}

TEST(SettingsDirectory, UsesAppDataOnWindows) {
  const EnvironmentLookup environment =
      Environment({{"APPDATA", R"(C:\Users\ada\AppData\Roaming)"}});
  EXPECT_EQ(SettingsDirectory("demo", environment, SettingsPlatform::kWindows),
            path(R"(C:\Users\ada\AppData\Roaming)") / "DearStorybook" / "demo");
}

TEST(SettingsDirectory, IsEmptyWithoutAHomeDirectory) {
  const EnvironmentLookup environment = Environment({});
  EXPECT_EQ(SettingsDirectory("demo", environment, SettingsPlatform::kLinux), path());
  EXPECT_EQ(SettingsDirectory("demo", environment, SettingsPlatform::kMacOs), path());
  EXPECT_EQ(SettingsDirectory("demo", environment, SettingsPlatform::kWindows), path());
}

TEST(SettingsDirectory, TurnsTheNameIntoOneSafeComponent) {
  const EnvironmentLookup environment = Environment({{"HOME", "/home/ada"}});
  const path base = path("/home/ada") / ".config" / "dearstorybook";
  EXPECT_EQ(SettingsDirectory("Demo Storybook/../x", environment, SettingsPlatform::kLinux),
            base / "demo-storybook-x");
  EXPECT_EQ(SettingsDirectory("Kijelzők", environment, SettingsPlatform::kLinux),
            base / "kijelzok");
  EXPECT_EQ(SettingsDirectory("", environment, SettingsPlatform::kLinux), base / "storybook");
}

}  // namespace
}  // namespace dsb::app_ui
