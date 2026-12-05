#pragma once

#include "dsb/base/expected.h"
#include "dsb/harness/render_story.h"
#include "dsb/snapshot/test_types.h"

namespace dsb::snapshot {

/// Judges one render for the smoke test and records the verdict in `result` (status, message,
/// metrics and logs). The story passes when it rendered (no failed IM_ASSERT, no exception),
/// logged nothing at warning level or above (story warnings and errors, ImGui usage errors
/// that ImGui recovered from), and drew something: at least one vertex in a non-empty image.
void CheckSmoke(const Expected<harness::RenderOutput>& render, TestCaseResult& result);

}  // namespace dsb::snapshot
