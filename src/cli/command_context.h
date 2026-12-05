#pragma once

#include <filesystem>
#include <istream>
#include <ostream>
#include <string_view>

#include "dsb/services/workbench_service.h"

#include "commands.h"

namespace dsb::cli {

/// What a running command works with. Every pointer is set and outlives the command.
struct CommandContext {
  services::WorkbenchService* service = nullptr;
  std::istream* in = nullptr;  ///< Only the mcp command reads it.
  std::ostream* out = nullptr;
  std::ostream* err = nullptr;
  std::filesystem::path working_dir{};  ///< Absolute.
  bool colour = false;                  ///< See CliEnvironment::colour.
  std::string_view program{};           ///< The storybook's command, StorybookInfo::name.
  GlobalOptions global{};               ///< As given, for a child of this program to inherit.
};

}  // namespace dsb::cli
