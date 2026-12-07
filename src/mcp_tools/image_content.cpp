#include "image_content.h"

#include <cstdint>
#include <initializer_list>
#include <utility>
#include <vector>

#include "dsb/image/png.h"

namespace dsb::mcp_tools {

Expected<mcp::ContentBlock> PngBlock(const Image& image) {
  Expected<std::vector<std::uint8_t>> png = EncodePng(image);
  if (!png) {
    return Unexpected(std::move(png).error());
  }
  return mcp::ContentBlock::Image(std::move(png).value(), "image/png");
}

Expected<std::vector<mcp::ContentBlock>> PngBlocks(std::initializer_list<const Image*> images) {
  std::vector<mcp::ContentBlock> blocks;
  blocks.reserve(images.size());
  for (const Image* image : images) {
    if (image->Empty()) {
      continue;
    }
    Expected<mcp::ContentBlock> block = PngBlock(*image);
    if (!block) {
      return Unexpected(std::move(block).error());
    }
    blocks.push_back(std::move(block).value());
  }
  return blocks;
}

}  // namespace dsb::mcp_tools
