#include "cli_output.h"

#include <filesystem>
#include <string_view>

#include "dsb/base/file_io.h"
#include "dsb/cli/cli.h"

namespace dsb::cli {

int Fail(const Error& error, const CommandContext& context) {
  *context.err << "error: " << error.message;
  if (!error.context.empty() && error.message.find(error.context) == std::string::npos) {
    *context.err << " (at " << error.context << ')';
  }
  *context.err << '\n';
  return ToInt(ExitCode::kRuntimeError);
}

std::filesystem::path ResolvePath(std::string_view path, const CommandContext& context) {
  return (context.working_dir / std::filesystem::path(path)).lexically_normal();
}

Expected<void> WriteText(std::string_view output, std::string_view text,
                         const CommandContext& context) {
  if (output.empty() || output == "-") {
    *context.out << text;
    return {};
  }
  return WriteFileAtomic(ResolvePath(output, context), text);
}

}  // namespace dsb::cli
