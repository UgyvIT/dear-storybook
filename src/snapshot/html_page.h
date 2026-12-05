#pragma once

#include <span>
#include <string>

#include "dsb/snapshot/test_types.h"

#include "report_images.h"

namespace dsb::snapshot {

/// The report page of `result`: the verdict and totals, a toolbar (problems / all, image zoom),
/// and the cases grouped by story in order of first appearance. `images[i]` are the copied
/// images of `result.cases[i]`. Self-contained: the style sheet and the script are inline and
/// the only references are the relative image URLs.
[[nodiscard]] std::string RenderReportPage(const TestRunResult& result,
                                           std::span<const CaseImages> images);

}  // namespace dsb::snapshot
