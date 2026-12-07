#include "html_page.h"

#include <array>
#include <cstddef>
#include <format>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "html_case.h"
#include "html_template.h"
#include "xml_escape.h"

namespace dsb::snapshot {
namespace {

// The cases of one story, in run order.
struct StoryGroup {
  const TestCaseResult* first = nullptr;
  std::vector<std::size_t> cases{};
  bool problem = false;
};

std::vector<StoryGroup> GroupByStory(const TestRunResult& result) {
  std::vector<StoryGroup> groups;
  std::map<std::string, std::size_t, std::less<>> index;
  for (std::size_t i = 0; i < result.cases.size(); ++i) {
    const TestCaseResult& c = result.cases[i];
    const auto [found, added] = index.try_emplace(c.story_id, groups.size());
    if (added) {
      groups.push_back({.first = &c});
    }
    StoryGroup& group = groups[found->second];
    group.cases.push_back(i);
    group.problem = group.problem || IsProblem(c.status);
  }
  return groups;
}

// "2 passed", "1 missing baseline", "3 errors".
std::string Total(TestStatus status, int count) {
  const bool one = count == 1;
  switch (status) {
    case TestStatus::kMissingBaseline:
      return std::format("{} {}", count, one ? "missing baseline" : "missing baselines");
    case TestStatus::kError:
      return std::format("{} {}", count, one ? "error" : "errors");
    case TestStatus::kPassed:
    case TestStatus::kFailed:
    case TestStatus::kUpdated:
    case TestStatus::kSkipped:
      break;
  }
  return std::format("{} {}", count, TestStatusName(status));
}

int Problems(const TestRunResult& result) {
  return result.failed + result.missing + result.errors;
}

std::string Verdict(const TestRunResult& result) {
  const int problems = Problems(result);
  const int total = result.Total();
  const std::string_view cases = total == 1 ? "case" : "cases";
  if (total == 0) {
    return "No cases ran";
  }
  if (problems == 0 && result.passed < total) {  // some skipped or updated
    return std::format("No problems in {} {}", total, cases);
  }
  if (problems == 0) {
    return total == 1 ? std::string("1 case passed") : std::format("All {} cases passed", total);
  }
  return std::format("{} {} in {} {}", problems, problems == 1 ? "problem" : "problems", total,
                     cases);
}

void AppendDocumentStart(std::string& html, const TestRunResult& result) {
  html += "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n";
  html += R"(<meta name="viewport" content="width=device-width, initial-scale=1">)";
  html += std::format("\n<title>DearStorybook test report: {}</title>\n<style>", Verdict(result));
  html += kReportStyle;
  html += "</style>\n</head>\n";
  html += std::format(R"(<body class="no-js" data-problems="{}">)", Problems(result));
  html += "\n<div class=\"page\">\n";
}

void AppendHeader(std::string& html, const TestRunResult& result) {
  html += "<header class=\"top\">\n<h1>DearStorybook test report</h1>\n";
  html += std::format(R"(<p class="verdict {}">{}</p>)", Problems(result) > 0 ? "problems" : "ok",
                      Verdict(result));
  html += std::format(
      "\n<p class=\"meta\">Ran in {}{}</p>\n</header>\n", FormatDuration(result.duration_ms),
      result.stopped_early ? " · stopped at the first problem (fail-fast); later cases did not run"
                           : "");
  const std::array<std::pair<TestStatus, int>, 6> totals{
      {{TestStatus::kPassed, result.passed},
       {TestStatus::kFailed, result.failed},
       {TestStatus::kMissingBaseline, result.missing},
       {TestStatus::kUpdated, result.updated},
       {TestStatus::kSkipped, result.skipped},
       {TestStatus::kError, result.errors}}};
  html += "<ul class=\"totals\">";
  for (const auto& [status, count] : totals) {
    html += std::format(R"(<li class="badge {}{}">{}</li>)", TestStatusName(status),
                        count == 0 ? " zero" : "", Total(status, count));
  }
  html += "</ul>\n";
}

void AppendToolbar(std::string& html, const TestRunResult& result) {
  html += R"(<nav class="toolbar" aria-label="Report view"><span class="label">Show</span>)";
  html += R"(<div class="segmented" id="filters" role="group" aria-label="Show">)";
  html += std::format(
      R"(<button type="button" data-filter="problems" aria-pressed="false">Problems ({})</button>)",
      Problems(result));
  html += std::format(
      R"(<button type="button" data-filter="all" aria-pressed="true">All ({})</button></div>)",
      result.Total());
  html += R"(<span class="label">Zoom</span>)";
  html += R"(<div class="segmented" id="zoom" role="group" aria-label="Zoom">)";
  for (const int factor : {1, 2, 4}) {
    html += std::format(R"(<button type="button" data-zoom="{0}" aria-pressed="{1}">{0}x</button>)",
                        factor, factor == 1 ? "true" : "false");
  }
  html += "</div></nav>\n";
}

void AppendStories(std::string& html, const TestRunResult& result,
                   std::span<const CaseImages> images) {
  html += "<main>\n";
  if (result.cases.empty()) {
    html += "<p class=\"empty\">No cases ran. Check the filter and the selected kinds.</p>\n";
  }
  const CaseImages none;
  for (const StoryGroup& group : GroupByStory(result)) {
    html += std::format(R"(<section class="story{}">)", group.problem ? " problem" : "");
    html += std::format("\n<h2>{} <code>{}</code></h2>\n", EscapeXmlText(group.first->story_path),
                        EscapeXmlText(group.first->story_id));
    for (const std::size_t i : group.cases) {
      AppendCaseHtml(html, result.cases[i], i < images.size() ? images[i] : none);
    }
    html += "</section>\n";
  }
  html += "</main>\n";
}

}  // namespace

std::string RenderReportPage(const TestRunResult& result, std::span<const CaseImages> images) {
  std::string html;
  AppendDocumentStart(html, result);
  AppendHeader(html, result);
  AppendToolbar(html, result);
  AppendStories(html, result, images);
  html += "</div>\n<script>";
  html += kReportScript;
  html += "</script>\n</body>\n</html>\n";
  return html;
}

}  // namespace dsb::snapshot
