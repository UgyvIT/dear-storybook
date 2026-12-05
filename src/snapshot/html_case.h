#pragma once

#include <string>
#include <string_view>

#include "dsb/snapshot/test_types.h"

#include "report_images.h"

namespace dsb::snapshot {

/// "3.5 ms" below a second, "1.23 s" from there on.
[[nodiscard]] std::string FormatDuration(double milliseconds);

/// What a status badge says: "Passed", "Failed", "Missing baseline", "Updated", "Skipped" or
/// "Error".
[[nodiscard]] std::string_view StatusLabel(TestStatus status) noexcept;

/// Appends one case as an <article>: its status, kind, mode, message and time; the render's
/// metrics; the story's log (smoke cases); and its images with the baseline / actual / diff /
/// side-by-side toggle. All text is escaped.
void AppendCaseHtml(std::string& html, const TestCaseResult& c, const CaseImages& images);

}  // namespace dsb::snapshot
