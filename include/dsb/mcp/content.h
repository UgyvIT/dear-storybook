#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace dsb::mcp {

/// One MCP content block, as tool results and prompt messages carry them: text, or an image
/// whose bytes travel base64-encoded.
struct ContentBlock {
  /// The kind of block.
  enum class Type { kText, kImage };

  /// Which of the members below apply.
  Type type = Type::kText;
  /// kText: the text.
  std::string text{};
  /// kImage: the MIME type of `data`, e.g. "image/png".
  std::string mime_type{};
  /// kImage: the encoded image file (for example a PNG), not raw pixels.
  std::vector<std::uint8_t> data{};

  /// A text block.
  [[nodiscard]] static ContentBlock Text(std::string text);

  /// An image block; `bytes` is an encoded image of type `mime_type`.
  [[nodiscard]] static ContentBlock Image(std::vector<std::uint8_t> bytes,
                                          std::string mime_type = "image/png");
};

}  // namespace dsb::mcp
