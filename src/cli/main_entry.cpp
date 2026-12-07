#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "dsb/cli/cli.h"
#include "dsb/cli/storybook_info.h"
#include "dsb/core/registry.h"
#include "dsb/main.h"

#include "terminal.h"

namespace dsb {

int Main(int argc, char** argv) {
  const std::span<char*> arguments(argv, static_cast<std::size_t>(argc));
  std::vector<std::string> args;
  for (std::size_t i = 1; i < arguments.size(); ++i) {
    args.emplace_back(arguments[i]);
  }
  cli::CliEnvironment environment;
  environment.colour = cli::StdoutWantsColour();
  return cli::RunCli(args, Registry::Global(), cli::CurrentStorybookInfo(), environment);
}

}  // namespace dsb
