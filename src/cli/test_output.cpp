#include "test_output.h"

#include <cmath>
#include <cstddef>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>

namespace dsb::cli {
namespace {

using snapshot::TestCaseResult;
using snapshot::TestRunResult;
using snapshot::TestStatus;

constexpr std::string_view kIndent = "                   ";  // under the story id
constexpr std::string_view kReset = "\x1b[0m";

struct StatusStyle {
  std::string_view label;
  std::string_view colour;  // the ANSI escape that starts it
};

StatusStyle StyleOf(TestStatus status) noexcept {
  switch (status) {
    case TestStatus::kPassed:
      return {.label = "PASS", .colour = "\x1b[32m"};
    case TestStatus::kFailed:
      return {.label = "FAIL", .colour = "\x1b[31m"};
    case TestStatus::kMissingBaseline:
      return {.label = "MISSING", .colour = "\x1b[33m"};
    case TestStatus::kUpdated:
      return {.label = "UPDATED", .colour = "\x1b[36m"};
    case TestStatus::kSkipped:
      return {.label = "SKIP", .colour = "\x1b[2m"};
    case TestStatus::kError:
      return {.label = "ERROR", .colour = "\x1b[1;31m"};
  }
  return {.label = "?", .colour = ""};
}

std::string Painted(std::string_view text, std::string_view colour, bool enabled) {
  return enabled ? std::format("{}{}{}", colour, text, kReset) : std::string(text);
}

void AppendIndented(std::string& out, std::string_view text) {
  while (!text.empty()) {
    const std::size_t end = text.find('\n');
    out += std::format("{}{}\n", kIndent, text.substr(0, end));
    text = end == std::string_view::npos ? std::string_view() : text.substr(end + 1);
  }
}

void AppendPath(std::string& out, std::string_view role, const std::filesystem::path& path) {
  if (!path.empty()) {
    out += std::format("{}{}: {}\n", kIndent, role, path.string());
  }
}

std::string Duration(double milliseconds) {
  constexpr double kMillisecondsPerSecond = 1000.0;
  // Compared as printed: 999.7 ms rounds to a second, which reads "1.00 s", not "1000 ms".
  if (std::round(milliseconds) < kMillisecondsPerSecond) {
    return std::format("{:.0f} ms", milliseconds);
  }
  return std::format("{:.2f} s", milliseconds / kMillisecondsPerSecond);
}

// ", 2 failed": empty when there were none.
std::string Count(int count, std::string_view singular, std::string_view plural) {
  if (count == 0) {
    return {};
  }
  return std::format(", {} {}", count, count == 1 ? singular : plural);
}

}  // namespace

std::string FormatTestCase(const TestCaseResult& test, bool colour) {
  const StatusStyle style = StyleOf(test.status);
  // Padded before painting: escapes would count as width.
  std::string out =
      std::format("{}  {:<8}  {}", Painted(std::format("{:<7}", style.label), style.colour, colour),
                  snapshot::TestKindName(test.kind), test.story_id);
  if (!test.mode.empty()) {
    out += std::format("  {}", test.mode);
  }
  out += '\n';
  AppendIndented(out, test.message);
  AppendPath(out, "actual", test.actual_path);
  AppendPath(out, "diff", test.diff_path);
  return out;
}

std::string FormatTestSummary(const TestRunResult& result, bool colour) {
  const bool passed = result.Succeeded();
  const std::string verdict =
      Painted(passed ? "PASSED" : "FAILED", passed ? "\x1b[1;32m" : "\x1b[1;31m", colour);
  const int total = result.Total();
  std::string out = std::format("{}: {} {}, {} passed", verdict, total,
                                total == 1 ? "case" : "cases", result.passed);
  out += Count(result.failed, "failed", "failed");
  out += Count(result.missing, "missing baseline", "missing baselines");
  out += Count(result.updated, "updated", "updated");
  out += Count(result.skipped, "skipped", "skipped");
  out += Count(result.errors, "error", "errors");
  out += std::format(" in {}\n", Duration(result.duration_ms));
  if (result.stopped_early) {
    out += "Stopped at the first problem (--fail-fast); the remaining cases did not run.\n";
  }
  return out;
}

}  // namespace dsb::cli
