#pragma once

#include <filesystem>
#include <ostream>

#include "dsb/services/workbench_service.h"

namespace dsb::cli {

/// What a running command works with. Every pointer is set and outlives the command.
struct CommandContext {
  services::WorkbenchService* service = nullptr;
  std::ostream* out = nullptr;
  std::ostream* err = nullptr;
  std::filesystem::path working_dir{};  ///< Absolute.
  bool colour = false;                  ///< See CliEnvironment::colour.
};

}  // namespace dsb::cli
