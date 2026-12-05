#pragma once

#include <filesystem>

#include "dsb/base/expected.h"
#include "dsb/snapshot/test_types.h"

namespace dsb::snapshot {

/// Writes a test run as a report for people, to review in any browser without a server:
///
/// - `<directory>/index.html`, one self-contained page with inline style and script: the
///   verdict and totals, the cases grouped by story, each with its status, mode, message,
///   metrics and (smoke cases) log;
/// - `<directory>/images/<story-id>/<mode-id>.<role>.png`, copies of the images to review:
///   baseline, actual and diff of a failed snapshot, the actual image of a missing baseline,
///   the new baseline and diff of an updated one.
///
/// The page shows the problems first (a problems / all filter), and the images of a case side
/// by side or one at a time (a baseline / actual / diff toggle), at 1x, 2x or 4x with crisp
/// pixels. It follows the workbench's design tokens, dark or light as the browser prefers.
/// Without script it still shows everything.
///
/// The directory can be moved or archived as a whole, e.g. as a CI artifact. Images left by an
/// earlier report in the same directory stay but are no longer referenced; an evidence file
/// that no longer exists is shown as unavailable. Fails when the directory, an image or the
/// page cannot be written.
[[nodiscard]] Expected<void> WriteHtmlReport(const TestRunResult& result,
                                             const std::filesystem::path& directory);

}  // namespace dsb::snapshot
