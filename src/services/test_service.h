#pragma once

#include "dsb/base/expected.h"
#include "dsb/services/dto.h"
#include "dsb/snapshot/test_types.h"

#include "project_context.h"

namespace dsb::services {

/// See WorkbenchService::RunTests.
[[nodiscard]] Expected<snapshot::TestRunResult> RunStoryTests(const ProjectContext& project,
                                                              const TestParams& params,
                                                              const TestProgress& progress);

/// The modes a test run uses for stories without their own: the params' expressions and
/// axes, else the project's default modes.
[[nodiscard]] Expected<std::vector<Mode>> TestRunModes(const ProjectContext& project,
                                                       const TestParams& params);

}  // namespace dsb::services
