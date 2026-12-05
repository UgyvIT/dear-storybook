#pragma once

#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include "dsb/cli/cli.h"

#include "support/fixture_storybook.h"
#include "support/temp_dir.h"

namespace dsb::cli::testing {

/// What one run of the command line printed and returned.
struct CliRun {
  int exit_code = 0;
  std::string out;
  std::string err;
};

/// Runs the command line on the fixture storybook in an empty temporary working directory.
class CliHarness {
 public:
  [[nodiscard]] CliRun Run(const std::vector<std::string>& args,
                           const StorybookInfo& info = {.name = "storybook"}) const {
    std::ostringstream out;
    std::ostringstream err;
    const int code =
        RunCli(args, stories_.Get(), info, {.out = &out, .err = &err, .working_dir = temp_.Path()});
    return {.exit_code = code, .out = out.str(), .err = err.str()};
  }

  [[nodiscard]] const std::filesystem::path& WorkingDir() const { return temp_.Path(); }

 private:
  dsb::testing::FixtureStorybook stories_;
  dsb::testing::TempDir temp_;
};

}  // namespace dsb::cli::testing
