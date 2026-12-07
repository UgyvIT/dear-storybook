// Where each operating system keeps per-user settings.

#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/slug.h"

#include "settings.h"

namespace dsb::app_ui {
namespace {

// The storybook's name as one safe path component: no separators, dots or reserved names.
std::string DirectoryName(std::string_view storybook_name) {
  return storybook_name.empty() ? std::string("storybook") : Slugify(storybook_name);
}

// The value of `name` as a base directory on Linux or macOS. Only absolute paths qualify, as
// the XDG base directory specification demands, so that a relative value cannot scatter files
// into the current directory. Checked as text, so the rule holds on every build host.
std::filesystem::path PosixBase(const EnvironmentLookup& environment, std::string_view name) {
  std::string value = environment(name);
  return value.starts_with('/') ? std::filesystem::path(std::move(value)) : std::filesystem::path();
}

std::filesystem::path LinuxBase(const EnvironmentLookup& environment) {
  if (std::filesystem::path config = PosixBase(environment, "XDG_CONFIG_HOME"); !config.empty()) {
    return config / "dearstorybook";
  }
  const std::filesystem::path home = PosixBase(environment, "HOME");
  return home.empty() ? home : home / ".config" / "dearstorybook";
}

std::filesystem::path MacOsBase(const EnvironmentLookup& environment) {
  const std::filesystem::path home = PosixBase(environment, "HOME");
  return home.empty() ? home : home / "Library" / "Application Support" / "DearStorybook";
}

std::filesystem::path WindowsBase(const EnvironmentLookup& environment) {
  const std::string app_data = environment("APPDATA");
  return app_data.empty() ? std::filesystem::path()
                          : std::filesystem::path(app_data) / "DearStorybook";
}

std::string RealEnvironment(std::string_view name) {
  // Read once at startup, before any other thread exists.
  const char* value = std::getenv(std::string(name).c_str());  // NOLINT(concurrency-mt-unsafe)
  return value == nullptr ? std::string() : std::string(value);
}

// The platform this binary was built for.
SettingsPlatform CurrentSettingsPlatform() noexcept {
#ifdef _WIN32
  return SettingsPlatform::kWindows;
#elif defined(__APPLE__)
  return SettingsPlatform::kMacOs;
#else
  return SettingsPlatform::kLinux;
#endif
}

}  // namespace

std::filesystem::path SettingsDirectory(std::string_view storybook_name,
                                        const EnvironmentLookup& environment,
                                        SettingsPlatform platform) {
  std::filesystem::path base;
  switch (platform) {
    case SettingsPlatform::kLinux:
      base = LinuxBase(environment);
      break;
    case SettingsPlatform::kMacOs:
      base = MacOsBase(environment);
      break;
    case SettingsPlatform::kWindows:
      base = WindowsBase(environment);
      break;
  }
  return base.empty() ? base : base / DirectoryName(storybook_name);
}

std::filesystem::path SettingsDirectory(std::string_view storybook_name) {
  return SettingsDirectory(storybook_name, RealEnvironment, CurrentSettingsPlatform());
}

}  // namespace dsb::app_ui
