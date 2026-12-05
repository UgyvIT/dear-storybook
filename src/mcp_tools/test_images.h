#pragma once

#include <cstddef>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/mcp/content.h"
#include "dsb/services/workbench_service.h"
#include "dsb/snapshot/test_types.h"

namespace dsb::mcp_tools {

/// Pictures of what went wrong in a test run, at most `limit` of them, each after a text block
/// naming its case: the baseline / actual / diff triptych of a changed snapshot, the current
/// image of a missing baseline. Smoke failures have no picture; their logs say more. An image
/// that cannot be produced is skipped; the case's message already says what failed.
[[nodiscard]] std::vector<mcp::ContentBlock> FailureImages(
    const snapshot::TestRunResult& result, const services::WorkbenchService& service,
    std::size_t limit);

}  // namespace dsb::mcp_tools
