// `test`: runs the smoke and snapshot tests, prints each case and a summary, writes the
// reports, and exits 0 only when no case failed, missed its baseline or had an error.

#include <algorithm>
#include <array>
#include <filesystem>
#include <format>
#include <memory>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include <CLI/CLI.hpp>
#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/cli/cli.h"
#include "dsb/services/dto_json.h"
#include "dsb/snapshot/html_report.h"
#include "dsb/snapshot/junit_report.h"

#include "cli_output.h"
#include "command_set.h"
#include "common_options.h"
#include "test_output.h"

namespace dsb::cli {
namespace {

using snapshot::TestKind;
using snapshot::TestRunResult;

constexpr std::array kKinds{TestKind::kSmoke, TestKind::kSnapshot};

void AddModeAxisOptions(CLI::App& command, ModeAxisLists& axes) {
  const auto add = [&command](const char* flag, std::string& list, const char* axis) {
    command.add_option(flag, list, std::format("Test every {} in this list (a,b,...)", axis))
        ->type_name("LIST");
  };
  add("--theme", axes.themes, "theme");
  add("--accent", axes.accents, "accent");
  add("--density", axes.densities, "density");
  add("--locale", axes.locales, "locale");
  add("--scale", axes.scales, "scale");
  add("--viewport", axes.viewports, "viewport");
}

// The parser accepts only the names of kKinds, so every name maps to a kind.
std::vector<TestKind> KindsFrom(const std::vector<std::string>& names) {
  if (names.empty()) {
    return {kKinds.begin(), kKinds.end()};
  }
  std::vector<TestKind> kinds;
  for (const TestKind kind : kKinds) {
    if (std::ranges::find(names, snapshot::TestKindName(kind)) != names.end()) {
      kinds.push_back(kind);
    }
  }
  return kinds;
}

std::vector<std::string> KindNames() {
  std::vector<std::string> names;
  names.reserve(kKinds.size());
  for (const TestKind kind : kKinds) {
    names.emplace_back(snapshot::TestKindName(kind));
  }
  return names;
}

// Writes the reports asked for and says where they are. Fails at the first that cannot be
// written.
Expected<void> WriteReports(const TestCommand& command, const TestRunResult& result,
                            const CommandContext& context) {
  if (!command.junit.empty()) {
    const std::filesystem::path path = ResolvePath(command.junit, context);
    if (Expected<void> written = snapshot::WriteJUnit(result, path); !written) {
      return written;
    }
    if (!command.json) {
      *context.out << std::format("JUnit report: {}\n", path.string());
    }
  }
  if (!command.html.empty()) {
    const std::filesystem::path directory = ResolvePath(command.html, context);
    if (Expected<void> written = snapshot::WriteHtmlReport(result, directory); !written) {
      return written;
    }
    if (!command.json) {
      *context.out << std::format("HTML report: {}\n", (directory / "index.html").string());
    }
  }
  return {};
}

}  // namespace

void AddTestCommand(CLI::App& root, CommandLine& line) {
  auto command = std::make_shared<TestCommand>();
  CLI::App* test = root.add_subcommand("test", "Run the smoke and snapshot tests");
  test->add_option("--filter", command->filter, "Only stories matching these globs (a,b,...)")
      ->type_name("GLOB");
  test->add_option("--modes", command->modes,
                   "Test in these modes instead of each story's own (repeatable)")
      ->type_name("EXPR")
      // One expression per --modes, kept whole: expressions contain commas, and a second word
      // after one is a mistake, not another expression.
      ->expected(1)
      ->allow_extra_args(false)
      ->take_all();
  AddModeAxisOptions(*test, command->axes);
  test->add_option("--kinds", command->kinds, "The checks to run (default: smoke,snapshot)")
      ->type_name("LIST")
      ->delimiter(',')
      ->check(CLI::IsMember(KindNames()));
  test->add_flag("--update-baselines", command->update_baselines,
                 "Write missing and changed baselines instead of failing");
  test->add_flag("--fail-fast", command->fail_fast, "Stop at the first problem");
  test->add_option("--junit", command->junit, "Also write a JUnit XML report")
      ->type_name("FILE")
      ->check(NonEmptyPath());
  test->add_option("--html", command->html, "Also write an HTML report into this directory")
      ->type_name("DIR")
      ->check(NonEmptyPath());
  test->add_option("--out", command->out, "Where failed cases leave their images")
      ->type_name("DIR")
      ->check(NonEmptyPath());
  test->add_flag("--json", command->json, "Print the run as JSON");
  test->final_callback([&line, command] { line.command = *command; });
}

int RunTestCommand(const TestCommand& command, const CommandContext& context) {
  services::TestProgress progress;
  if (!command.json) {
    progress = [&context](const snapshot::TestCaseResult& test) {
      *context.out << FormatTestCase(test, context.colour) << std::flush;
    };
  }
  const Expected<TestRunResult> result = context.service->RunTests(
      {.filter = command.filter,
       .modes = command.modes,
       .axes = command.axes,
       .kinds = KindsFrom(command.kinds),
       .update_baselines = command.update_baselines,
       .fail_fast = command.fail_fast,
       .output_dir =
           command.out.empty() ? std::filesystem::path() : ResolvePath(command.out, context)},
      progress);
  if (!result) {
    return Fail(result.error(), context);
  }
  *context.out << (command.json ? DumpJsonPretty(Json(*result))
                                : FormatTestSummary(*result, context.colour));
  if (Expected<void> written = WriteReports(command, *result, context); !written) {
    return Fail(written.error(), context);
  }
  return ToInt(result->Succeeded() ? ExitCode::kSuccess : ExitCode::kTestFailures);
}

}  // namespace dsb::cli
