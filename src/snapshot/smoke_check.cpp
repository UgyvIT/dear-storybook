#include "smoke_check.h"

#include <algorithm>
#include <format>
#include <string>

#include "dsb/base/log.h"
#include "dsb/harness/log_capture.h"

namespace dsb::snapshot {
namespace {

bool IsWarning(const harness::LogEntry& entry) {
  return entry.level >= LogLevel::kWarn;
}

// "2 warnings; the first: imgui-error: Missing PopID()". The count includes entries the
// bounded log dropped, which then cannot be quoted.
std::string DescribeWarnings(const harness::RenderOutput& output) {
  const int count = output.metrics.warning_count;
  std::string message = std::format("Logged {} {}", count, count == 1 ? "warning" : "warnings");
  const auto first = std::ranges::find_if(output.logs, IsWarning);
  if (first != output.logs.end()) {
    message +=
        std::format("; the first: {}: {}", harness::LogSourceName(first->source), first->message);
  }
  return message;
}

bool DrewNothing(const harness::RenderOutput& output) {
  return output.image.Empty() || output.metrics.vertices == 0;
}

}  // namespace

void CheckSmoke(const Expected<harness::RenderOutput>& render, TestCaseResult& result) {
  if (!render) {
    result.status = TestStatus::kFailed;
    result.message = "The story failed to render: " + render.error().message;
    return;
  }
  const harness::RenderOutput& output = *render;
  result.metrics = output.metrics;
  result.logs = output.logs;
  if (output.metrics.warning_count > 0 || std::ranges::any_of(output.logs, IsWarning)) {
    result.status = TestStatus::kFailed;
    result.message = DescribeWarnings(output);
    return;
  }
  if (DrewNothing(output)) {
    result.status = TestStatus::kFailed;
    result.message = "The story drew nothing";
    return;
  }
  result.status = TestStatus::kPassed;
}

}  // namespace dsb::snapshot
