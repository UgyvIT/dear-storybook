#pragma once

#include <filesystem>
#include <iostream>
#include <span>
#include <string>

#include "dsb/cli/storybook_info.h"
#include "dsb/core/host_adapter.h"
#include "dsb/core/registry.h"

namespace dsb::cli {

/// Exit codes of the dearstorybook command line. Scripts and CI depend on them, so they never
/// change meaning.
enum class ExitCode : int {
  kSuccess = 0,
  kTestFailures = 1,       ///< Tests ran and some failed, missing baselines included.
  kUsage = 2,              ///< The command line is wrong.
  kRuntimeError = 3,       ///< An unknown story, an I/O failure, invalid args, a bad config.
  kRegistrationError = 4,  ///< The storybook registered conflicting components or stories.
  kUnavailable = 5,        ///< The feature is not part of this build.
};

/// The exit code as the process returns it.
[[nodiscard]] constexpr int ToInt(ExitCode code) noexcept {
  return static_cast<int>(code);
}

/// The process around one run of the command line. Tests replace the streams and the
/// working directory.
struct CliEnvironment {
  std::istream* in = &std::cin;         ///< MCP requests, for the mcp command.
  std::ostream* out = &std::cout;       ///< Results: tables, JSON, generated text.
  std::ostream* err = &std::cerr;       ///< Diagnostics, so that results can be piped.
  std::filesystem::path working_dir{};  ///< Relative paths start here; empty: the current one.
  /// Colour the results with ANSI escapes. Main sets it when stdout is a terminal that shows
  /// colour and NO_COLOR is not set; tests leave it off, so their output is plain text.
  bool colour = false;
  /// Where the storybook's host adapter registered; tests pass a slot of their own.
  const HostAdapterSlot* adapters = &HostAdapterSlot::Global();
};

/// Runs the dearstorybook command line on `registry`. `args` are the arguments after the
/// program name. Returns the process exit code (see ExitCode).
[[nodiscard]] int RunCli(std::span<const std::string> args, const Registry& registry,
                         const StorybookInfo& info, const CliEnvironment& environment = {});

}  // namespace dsb::cli
