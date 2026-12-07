#pragma once

// Rebuilding a storybook for MCP's reload: run the configured build and read the compiler's
// complaints out of its output, so that a model can fix them without the whole log.

#include <chrono>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/services/project_config.h"

namespace dsb::services {

/// One message of a compiler, linker or build tool.
struct Diagnostic {
  std::string file{};      ///< As the tool printed it; empty for a message without one.
  int line = 0;            ///< 1-based; 0 when unknown.
  int column = 0;          ///< 1-based; 0 when unknown.
  std::string severity{};  ///< "error", "warning" or "note"; a fatal error is an error.
  std::string message{};

  bool operator==(const Diagnostic&) const = default;
};

/// The most diagnostics ParseDiagnostics returns.
inline constexpr std::size_t kMaxDiagnostics = 100;

/// The diagnostics in a build's output, in order and each once:
/// - GCC and Clang: `file:line:col: error: message`, also without the column;
/// - MSVC: `file(line,col): error C2065: message`, also `file(line)`;
/// - linkers: GNU ld's `undefined reference to ...`, MSVC's `error LNK2019: ...`, Apple ld's
///   `Undefined symbols for architecture ...`, and tool lines such as `collect2: error: ...`;
/// - CMake: `CMake Error at file:line (command):` with its first indented message line.
/// Colour escapes are ignored. With more than kMaxDiagnostics, errors are kept before warnings
/// and warnings before notes, still in output order.
[[nodiscard]] std::vector<Diagnostic> ParseDiagnostics(std::string_view output);

/// What a build did.
struct BuildResult {
  bool built = false;  ///< The command ran and exited with 0 before its timeout.
  int exit_code = 0;
  bool timed_out = false;
  std::chrono::milliseconds duration{};
  std::vector<Diagnostic> diagnostics{};
  /// The end of the output (stdout, then stderr) without its colours, for when no diagnostic
  /// explains a failure.
  std::string output_tail{};
};

/// The most output BuildResult::output_tail keeps, in bytes.
inline constexpr std::size_t kBuildOutputTailBytes = 4096;

/// Runs `build.command` in `build.cwd` for at most `build.timeout_sec` seconds. Fails with
/// kFailedPrecondition when no command is configured, and as RunProcess does when the program
/// cannot be started; a build that runs and fails is a result with `built` false.
[[nodiscard]] Expected<BuildResult> RunBuild(const BuildConfig& build);

}  // namespace dsb::services
