#include "html_case.h"

#include <cstdint>
#include <format>
#include <string>
#include <vector>

#include "dsb/base/log.h"
#include "dsb/harness/log_capture.h"

#include "xml_escape.h"

namespace dsb::snapshot {
namespace {

// The mode id, or the mode expressions of a story whose modes could not be read.
std::string_view ModeName(const TestCaseResult& c) {
  return c.mode_id.empty() ? std::string_view(c.mode) : std::string_view(c.mode_id);
}

std::string_view RoleLabel(const TestCaseResult& c, ImageRole role) {
  switch (role) {
    case ImageRole::kBaseline:
      return c.status == TestStatus::kUpdated ? "New baseline" : "Baseline";
    case ImageRole::kActual:
      return "Actual";
    case ImageRole::kDiff:
      return "Diff";
  }
  return "Image";
}

void AppendHead(std::string& html, const TestCaseResult& c) {
  html += std::format(R"(<div class="case-head"><span class="badge {}">{}</span>)",
                      TestStatusName(c.status), StatusLabel(c.status));
  html += std::format(R"(<span class="kind">{}</span><code class="mode" title="{}">{}</code>)",
                      TestKindName(c.kind), EscapeXmlAttribute(c.mode), EscapeXmlText(ModeName(c)));
  html += std::format(R"(<span class="message">{}</span><span class="time">{}</span></div>)",
                      EscapeXmlText(c.message), FormatDuration(c.duration_ms));
  html += '\n';
}

// "1 vertex", "16 vertices".
std::string Count(int count, std::string_view one, std::string_view many) {
  return std::format("{} {}", count, count == 1 ? one : many);
}

// "12 µs" below a millisecond, "1.50 ms" from there on.
std::string RenderTime(std::int64_t microseconds) {
  if (microseconds < 1000) {
    return std::format("{} \u00B5s", microseconds);
  }
  return std::format("{:.2f} ms", static_cast<double>(microseconds) / 1000.0);
}

void AppendMetrics(std::string& html, const harness::StoryMetrics& metrics) {
  if (metrics.image_width <= 0) {
    return;
  }
  html += std::format(
      "<p class=\"metrics\">{}\u00D7{} px \u00B7 {} \u00B7 {} \u00B7 {} render</p>\n",
      metrics.image_width, metrics.image_height, Count(metrics.vertices, "vertex", "vertices"),
      Count(metrics.draw_commands, "draw command", "draw commands"),
      RenderTime(metrics.render_time_us));
}

void AppendLog(std::string& html, const TestCaseResult& c) {
  if (c.logs.empty()) {
    return;
  }
  html += std::format(R"(<details{}><summary>Log ({} {})</summary><pre>)",
                      IsProblem(c.status) ? R"( open="")" : "", c.logs.size(),
                      c.logs.size() == 1 ? "entry" : "entries");
  for (const harness::LogEntry& entry : c.logs) {
    html += std::format(R"(<span class="log-{0}">[{0}] {1}: {2} (frame {3})</span>)",
                        LogLevelName(entry.level), harness::LogSourceName(entry.source),
                        EscapeXmlText(entry.message), entry.frame);
    html += '\n';
  }
  html += "</pre></details>\n";
}

void AppendViewButtons(std::string& html, const std::vector<ImageRole>& roles,
                       const TestCaseResult& c) {
  html += R"(<div class="segmented views" role="group" aria-label="Image">)";
  for (const ImageRole role : roles) {
    html += std::format(R"(<button type="button" data-view="{}" aria-pressed="false">{}</button>)",
                        ImageRoleName(role), RoleLabel(c, role));
  }
  html += R"(<button type="button" data-view="side" aria-pressed="true">Side by side</button>)";
  html += "</div>\n";
}

void AppendFigure(std::string& html, const TestCaseResult& c, ImageRole role,
                  const std::string& url) {
  html += std::format(R"(<figure data-role="{}">)", ImageRoleName(role));
  if (url.empty()) {
    html += R"(<div class="unavailable">Image not available</div>)";
  } else {
    html += std::format(R"(<div class="frame"><img src="{}" alt="{} of {} in {}" loading="lazy">)"
                        "</div>",
                        EscapeXmlAttribute(url), RoleLabel(c, role),
                        EscapeXmlAttribute(c.story_path), EscapeXmlAttribute(ModeName(c)));
  }
  html += std::format("<figcaption>{}</figcaption></figure>\n", RoleLabel(c, role));
}

void AppendEvidence(std::string& html, const TestCaseResult& c, const CaseImages& images) {
  std::vector<ImageRole> roles;
  for (const ImageRole role : kImageRoles) {
    if (ShowsImage(c, role)) {
      roles.push_back(role);
    }
  }
  if (roles.empty()) {
    return;
  }
  const bool several = roles.size() > 1;
  html += std::format(R"(<div class="evidence" data-view="{}">)",
                      several ? "side" : ImageRoleName(roles.front()));
  html += '\n';
  if (several) {
    AppendViewButtons(html, roles, c);
  }
  html += "<div class=\"figures\">\n";
  for (const ImageRole role : roles) {
    AppendFigure(html, c, role, images.Url(role));
  }
  html += "</div></div>\n";
}

}  // namespace

std::string FormatDuration(double milliseconds) {
  if (milliseconds < 1000.0) {
    return std::format("{:.1f} ms", milliseconds);
  }
  return std::format("{:.2f} s", milliseconds / 1000.0);
}

std::string_view StatusLabel(TestStatus status) noexcept {
  switch (status) {
    case TestStatus::kPassed:
      return "Passed";
    case TestStatus::kFailed:
      return "Failed";
    case TestStatus::kMissingBaseline:
      return "Missing baseline";
    case TestStatus::kUpdated:
      return "Updated";
    case TestStatus::kSkipped:
      return "Skipped";
    case TestStatus::kError:
      return "Error";
  }
  return "Unknown";
}

void AppendCaseHtml(std::string& html, const TestCaseResult& c, const CaseImages& images) {
  html += std::format(R"(<article class="case{}" data-status="{}">)",
                      IsProblem(c.status) ? " problem" : "", TestStatusName(c.status));
  html += '\n';
  AppendHead(html, c);
  AppendMetrics(html, c.metrics);
  AppendLog(html, c);
  AppendEvidence(html, c, images);
  html += "</article>\n";
}

}  // namespace dsb::snapshot
