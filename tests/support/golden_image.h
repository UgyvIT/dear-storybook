#pragma once

#include <string_view>

#include <gtest/gtest.h>

#include "dsb/image/image.h"

namespace dsb::testing {

/// Compares a rendered image with a reviewed golden PNG under tests/golden/, pixel for pixel:
///
///     EXPECT_TRUE(MatchesGoldenImage("render/button.png", image));
///
/// Rendering is deterministic, so any difference fails. The failure reports the number and the
/// bounds of the differing pixels and writes <name>.actual.png and <name>.diff.png under the
/// build tree's golden-actual/. DSB_UPDATE_GOLDEN=1 rewrites the golden instead; look at every
/// new or changed PNG before committing it.
[[nodiscard]] ::testing::AssertionResult MatchesGoldenImage(std::string_view relative_path,
                                                            const Image& actual);

}  // namespace dsb::testing
