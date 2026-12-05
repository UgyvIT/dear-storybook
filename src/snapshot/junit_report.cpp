#include "dsb/snapshot/junit_report.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/file_io.h"
#include "dsb/base/log.h"
#include "dsb/harness/log_capture.h"

#include "xml_escape.h"

namespace dsb::snapshot {
namespace {

// The counts JUnit puts on <testsuites> and each <testsuite>.
struct Totals {
  int tests = 0;
  int failures = 0;  // failed cases and missing baselines
  int errors = 0;
  int skipped = 0;
  double milliseconds = 0.0;

  void Count(const TestCaseResult& c) {
    ++tests;
    milliseconds += c.duration_ms;
    if (c.status == TestStatus::kFailed || c.status == TestStatus::kMissingBaseline) {
      ++failures;
    } else if (c.status == TestStatus::kError) {
      ++errors;
    } else if (c.status == TestStatus::kSkipped) {
      ++skipped;
    }
  }
};

std::string Seconds(double milliseconds) {
  return std::format("{:.3f}", milliseconds / 1000.0);
}

std::string Counts(const Totals& totals) {
  return std::format(R"(tests="{}" failures="{}" errors="{}" skipped="{}")", totals.tests,
                     totals.failures, totals.errors, totals.skipped);
}

std::vector<TestKind> KindsInRunOrder(const TestRunResult& result) {
  std::vector<TestKind> kinds;
  for (const TestCaseResult& c : result.cases) {
    if (std::ranges::find(kinds, c.kind) == kinds.end()) {
      kinds.push_back(c.kind);
    }
  }
  return kinds;
}

// The mode id, or the mode expressions of a story whose modes could not be read.
std::string_view CaseName(const TestCaseResult& c) {
  return c.mode_id.empty() ? std::string_view(c.mode) : std::string_view(c.mode_id);
}

// The message, then the evidence files, then (smoke cases) the story's log, one per line.
std::string Details(const TestCaseResult& c) {
  std::string details = c.message;
  const std::array<std::pair<std::string_view, const std::filesystem::path*>, 3> files{
      {{"baseline", &c.baseline_path}, {"actual", &c.actual_path}, {"diff", &c.diff_path}}};
  for (const auto& [label, path] : files) {
    if (!path->empty()) {
      details += std::format("\n{}: {}", label, path->generic_string());
    }
  }
  for (const harness::LogEntry& entry : c.logs) {
    details += std::format("\n[{}] {}: {} (frame {})", LogLevelName(entry.level),
                           harness::LogSourceName(entry.source), entry.message, entry.frame);
  }
  return details;
}

// The element JUnit reports a case's outcome with; empty for passing cases.
std::string_view OutcomeElement(TestStatus status) {
  switch (status) {
    case TestStatus::kFailed:
    case TestStatus::kMissingBaseline:
      return "failure";
    case TestStatus::kError:
      return "error";
    case TestStatus::kSkipped:
      return "skipped";
    case TestStatus::kPassed:
    case TestStatus::kUpdated:
      break;
  }
  return "";
}

std::string_view FailureType(const TestCaseResult& c) {
  return c.status == TestStatus::kFailed ? TestKindName(c.kind) : TestStatusName(c.status);
}

// What goes between <testcase> and </testcase>; empty for a clean pass.
std::string CaseBody(const TestCaseResult& c) {
  const std::string_view element = OutcomeElement(c.status);
  if (c.status == TestStatus::kSkipped) {
    return std::format(R"(      <skipped message="{}"/>)", EscapeXmlAttribute(c.message));
  }
  if (!element.empty()) {
    return std::format(R"(      <{0} message="{1}" type="{2}">{3}</{0}>)", element,
                       EscapeXmlAttribute(c.message), FailureType(c), EscapeXmlText(Details(c)));
  }
  if (!c.message.empty()) {
    return std::format("      <system-out>{}</system-out>", EscapeXmlText(Details(c)));
  }
  return {};
}

void AppendCase(std::string& xml, const TestCaseResult& c) {
  xml += std::format(R"(    <testcase name="{}" classname="{}" time="{}")",
                     EscapeXmlAttribute(CaseName(c)), EscapeXmlAttribute(c.story_id),
                     Seconds(c.duration_ms));
  const std::string body = CaseBody(c);
  if (body.empty()) {
    xml += "/>\n";
  } else {
    xml += ">\n" + body + "\n    </testcase>\n";
  }
}

void AppendSuite(std::string& xml, const TestRunResult& result, TestKind kind) {
  Totals totals;
  std::string cases;
  for (const TestCaseResult& c : result.cases) {
    if (c.kind == kind) {
      totals.Count(c);
      AppendCase(cases, c);
    }
  }
  xml += std::format(R"(  <testsuite name="{}" {} time="{}">)", TestKindName(kind), Counts(totals),
                     Seconds(totals.milliseconds));
  xml += "\n" + cases + "  </testsuite>\n";
}

}  // namespace

std::string JUnitXml(const TestRunResult& result) {
  Totals totals;
  for (const TestCaseResult& c : result.cases) {
    totals.Count(c);
  }
  std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
  xml += std::format(R"(<testsuites name="DearStorybook" {} time="{}">)", Counts(totals),
                     Seconds(result.duration_ms));
  xml += '\n';
  for (const TestKind kind : KindsInRunOrder(result)) {
    AppendSuite(xml, result, kind);
  }
  xml += "</testsuites>\n";
  return xml;
}

Expected<void> WriteJUnit(const TestRunResult& result, const std::filesystem::path& path) {
  return WriteFileAtomic(path, JUnitXml(result));
}

}  // namespace dsb::snapshot
