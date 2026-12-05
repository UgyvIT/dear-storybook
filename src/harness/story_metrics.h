#pragma once

#include <cstdint>
#include <span>

#include "dsb/harness/metrics.h"

namespace dsb::harness {

/// The median render time of `frames` (the mean of the middle two for an even count), so one
/// slow frame (the first, which builds the font atlas) does not skew it; 0 without frames.
[[nodiscard]] std::int64_t MedianRenderTime(std::span<const FrameMetrics> frames);

}  // namespace dsb::harness
