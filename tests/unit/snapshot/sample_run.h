#pragma once

#include <filesystem>

#include "dsb/snapshot/test_types.h"

namespace dsb::testing {

/// A hand-made test run with every status, both kinds, logs, evidence paths, non-ASCII story
/// titles and text that needs escaping (markup characters, quotes, a control character and
/// malformed UTF-8). Times are fixed, so reports of it can be compared with golden files.
///
/// Evidence paths are relative to `root` (relative paths when it is empty); the files do not
/// exist until WriteSampleImages creates them.
[[nodiscard]] snapshot::TestRunResult SampleRun(const std::filesystem::path& root = {});

/// Writes a small PNG, different for each, at every evidence path of `run`.
void WriteSampleImages(const snapshot::TestRunResult& run);

}  // namespace dsb::testing
