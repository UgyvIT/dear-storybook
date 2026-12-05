#pragma once

// Requests and results of accepting a story's current image as its baseline.

#include <filesystem>
#include <string>

namespace dsb::services {

struct AcceptBaselineParams {
  std::string story{};
  /// A mode string ("dark", "light,compact,150"). Required: a baseline belongs to one mode,
  /// and a write must not depend on which mode happens to come first.
  std::string mode{};
};

/// What accepting wrote.
struct BaselineResult {
  std::string story{};
  std::string mode{};     ///< Canonical mode string.
  std::string mode_id{};  ///< The baseline's file name stem.
  std::filesystem::path path{};
  bool had_baseline = false;  ///< A baseline existed before (possibly unreadable).
  /// The image differs from the old baseline, or there was none, so the file was written. An
  /// identical image leaves the file untouched.
  bool changed = false;
  int width = 0;
  int height = 0;
};

}  // namespace dsb::services
