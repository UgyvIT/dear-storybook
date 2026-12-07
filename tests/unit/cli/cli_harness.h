#pragma once

#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/base/file_io.h"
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

/// Runs the command line on the fixture storybook in a temporary working directory.
class CliHarness {
 public:
  /// The working directory gets an empty config, where the command line's search for one stops:
  /// a config above the temporary directory (a checkout's, with TMPDIR inside it) would apply
  /// otherwise, and the tests would write into its directories.
  CliHarness() {
    if (Expected<void> written = WriteFileAtomic(temp_.Path() / "dearstorybook.json", "{}\n");
        !written) {
      throw std::runtime_error(written.error().ToString());
    }
  }

  [[nodiscard]] CliRun Run(const std::vector<std::string>& args,
                           const StorybookInfo& info = {.name = "storybook"}) const {
    return RunWith(args, info, false, "");
  }
  /// Run() with `input` as stdin.
  [[nodiscard]] CliRun RunWithInput(const std::vector<std::string>& args, const std::string& input,
                                    const StorybookInfo& info = {.name = "storybook"}) const {
    return RunWith(args, info, false, input);
  }

  /// Run() as if stdout were a colour terminal.
  [[nodiscard]] CliRun RunInColour(const std::vector<std::string>& args) const {
    return RunWith(args, {.name = "storybook"}, true, "");
  }

  [[nodiscard]] const std::filesystem::path& WorkingDir() const { return temp_.Path(); }

 private:
  [[nodiscard]] CliRun RunWith(const std::vector<std::string>& args, const StorybookInfo& info,
                               bool colour, const std::string& input) const {
    std::istringstream in(input);
    std::ostringstream out;
    std::ostringstream err;
    const int code = RunCli(
        args, stories_.Get(), info,
        {.in = &in, .out = &out, .err = &err, .working_dir = temp_.Path(), .colour = colour});
    return {.exit_code = code, .out = out.str(), .err = err.str()};
  }

  dsb::testing::FixtureStorybook stories_;
  dsb::testing::TempDir temp_;
};

}  // namespace dsb::cli::testing
