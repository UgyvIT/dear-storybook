#include "dsb/mcp/content.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace dsb::mcp {

ContentBlock ContentBlock::Text(std::string text) {
  return ContentBlock{.type = Type::kText, .text = std::move(text)};
}

ContentBlock ContentBlock::Image(std::vector<std::uint8_t> bytes, std::string mime_type) {
  return ContentBlock{
      .type = Type::kImage, .mime_type = std::move(mime_type), .data = std::move(bytes)};
}

}  // namespace dsb::mcp
