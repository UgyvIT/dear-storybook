#pragma once

#include <vector>

#include "dsb/base/expected.h"
#include "dsb/image/image.h"
#include "dsb/mcp/content.h"

namespace dsb::mcp_tools {

/// `image` as a PNG image block. Fails only when encoding fails.
[[nodiscard]] Expected<mcp::ContentBlock> PngBlock(const Image& image);

/// The image blocks of `images` that are not empty, in order: a story that drew nothing has
/// no picture to show, and its result says so in its metrics.
[[nodiscard]] Expected<std::vector<mcp::ContentBlock>> PngBlocks(
    std::initializer_list<const Image*> images);

}  // namespace dsb::mcp_tools
