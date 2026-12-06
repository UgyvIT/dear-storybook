// The platform-independent preparation of a spec before it is spawned.

#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <system_error>

#include "process_native.h"

namespace dsb::process_native {

Expected<ProcessSpec> Prepare(const ProcessSpec& spec) {
  ProcessSpec prepared = spec;
  const std::filesystem::path program(spec.program);
  if (program.has_parent_path() && program.is_relative()) {
    std::error_code error;
    const std::filesystem::path absolute = std::filesystem::absolute(program, error);
    if (!error) {
      prepared.program = absolute.string();
    }
  }
  if (!spec.working_dir.empty()) {
    std::error_code error;
    if (!std::filesystem::is_directory(spec.working_dir, error)) {
      return Unexpected(Error{.code = ErrorCode::kNotFound,
                              .message = std::format("Cannot run '{}' in '{}': no such directory",
                                                     spec.program, spec.working_dir.string()),
                              .context = spec.working_dir.string()});
    }
  }
  return prepared;
}

Expected<std::unique_ptr<Child>> StartPiped(const ProcessSpec& spec) {
  const Expected<ProcessSpec> prepared = Prepare(spec);
  if (!prepared) {
    return Unexpected(prepared.error());
  }
  return SpawnPiped(*prepared);
}

}  // namespace dsb::process_native
