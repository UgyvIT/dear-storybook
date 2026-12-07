// RunBuild: the configured build command, run where and as long as the project says.

#include "dsb/services/build_runner.h"

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/log.h"
#include "dsb/base/process.h"
#include "dsb/base/strings.h"

#include "terminal_escapes.h"

namespace dsb::services {
namespace {

// The last `limit` bytes of `text`, starting at a line when one begins in them, else at a
// character (UTF-8, as compilers quote names in it).
std::string Tail(std::string_view text, std::size_t limit) {
  if (text.size() <= limit) {
    return std::string(text);
  }
  const std::size_t cut = text.size() - limit;
  std::string_view tail = text.substr(cut);
  if (text[cut - 1] == '\n') {
    return std::string(tail);  // already at a line
  }
  const std::size_t line_end = tail.find('\n');
  if (line_end != std::string_view::npos && line_end + 1 < tail.size()) {
    tail.remove_prefix(line_end + 1);
  } else {
    while (!tail.empty() && (static_cast<unsigned char>(tail.front()) & 0xC0U) == 0x80U) {
      tail.remove_prefix(1);  // inside a character
    }
  }
  return std::string(tail);
}

// `output` without its colours and links, of which a cut could leave a piece at the start of the
// tail; line by line, as ParseDiagnostics reads it, so that one cut short ends with its line.
std::string Plain(std::string_view output) {
  std::string plain;
  plain.reserve(output.size());
  for (const std::string_view line : Split(output, '\n')) {
    plain += WithoutEscapes(line);
    plain += '\n';
  }
  plain.pop_back();  // after the last part, which no line break ends
  return plain;
}

// A relative program with a directory in it, such as ./scripts/build.sh, is the project's own:
// it starts from build.cwd, where the build runs, not from wherever the server was started.
std::string Program(const BuildConfig& build) {
  const std::filesystem::path program(build.command.front());
  if (program.is_relative() && program.has_parent_path() && !build.cwd.empty()) {
    return (build.cwd / program).lexically_normal().string();
  }
  return build.command.front();
}

}  // namespace

Expected<BuildResult> RunBuild(const BuildConfig& build) {
  if (build.command.empty()) {
    return Unexpected(Error{.code = ErrorCode::kFailedPrecondition,
                            .message = "The project has no build command; set build.command in "
                                       "dearstorybook.json to let reload rebuild the storybook",
                            .context = "/build/command"});
  }
  const ProcessSpec spec{.program = Program(build),
                         .args = {build.command.begin() + 1, build.command.end()},
                         .working_dir = build.cwd};
  LogInfo("build", "Running {} in {}", build.command.front(), build.cwd.string());
  const auto start = std::chrono::steady_clock::now();
  const Expected<ProcessResult> run = RunProcess(spec, {}, std::chrono::seconds(build.timeout_sec));
  if (!run) {
    return Unexpected(run.error());
  }
  BuildResult result{.built = !run->timed_out && run->exit_code == 0,
                     .exit_code = run->exit_code,
                     .timed_out = run->timed_out,
                     .duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::steady_clock::now() - start)};
  std::string output = run->out;
  if (!output.empty() && output.back() != '\n' && !run->err.empty()) {
    output += '\n';
  }
  output += run->err;
  result.diagnostics = ParseDiagnostics(output);
  result.output_tail = Tail(Plain(output), kBuildOutputTailBytes);
  LogInfo("build", "{} after {} ms with exit code {}{}", result.built ? "Built" : "Failed",
          result.duration.count(), result.exit_code, result.timed_out ? " (timed out)" : "");
  return result;
}

}  // namespace dsb::services
