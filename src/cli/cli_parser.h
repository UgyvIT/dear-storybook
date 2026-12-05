#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "commands.h"

namespace dsb::cli {

/// The result of parsing: a command line to run, or text to print and an exit code (help,
/// --version, usage errors).
struct ParseOutcome {
  std::optional<CommandLine> command_line{};
  int exit_code = 0;
  std::string out{};  ///< Help and version text.
  std::string err{};  ///< Usage errors.
};

/// Parses the arguments after the program name. Usage errors exit with ExitCode::kUsage.
[[nodiscard]] ParseOutcome ParseCommandLine(std::span<const std::string> args,
                                            std::string_view program_name);

}  // namespace dsb::cli
