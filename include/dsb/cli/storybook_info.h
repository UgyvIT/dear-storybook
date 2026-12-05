#pragma once

#include <filesystem>
#include <string>

namespace dsb::cli {

/// What a storybook executable bakes in. dsb_add_storybook generates a registrar for it, so
/// the executable finds its project from anywhere; without one the defaults apply.
struct StorybookInfo {
  std::string name = "dearstorybook";      ///< The program name in help, version and messages.
  std::filesystem::path default_config{};  ///< Used when --config is not given.
  std::filesystem::path default_snapshot_dir{};  ///< Used when the config names none.

  bool operator==(const StorybookInfo&) const = default;
};

/// The registered info, or the defaults when nothing registered any.
[[nodiscard]] StorybookInfo CurrentStorybookInfo();

/// Registers the info of the executable when constructed; place one static instance in the
/// executable. The last registration wins.
class StorybookInfoRegistrar {
 public:
  explicit StorybookInfoRegistrar(StorybookInfo info);
};

}  // namespace dsb::cli
