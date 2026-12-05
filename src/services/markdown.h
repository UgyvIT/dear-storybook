#pragma once

#include <string>
#include <string_view>

namespace dsb::services::markdown {

// Building blocks for generated Markdown (GitHub flavour). Each escapes its input so that
// text from docs and args cannot break the surrounding structure.

/// Inline code that survives backticks in `text`; empty text stays empty.
[[nodiscard]] std::string Code(std::string_view text);

/// A fenced code block; the fence is longer than any backtick run in `code`.
[[nodiscard]] std::string CodeBlock(std::string_view language, std::string_view code);

/// Text for one table cell: pipes escaped, line breaks turned into spaces.
[[nodiscard]] std::string Cell(std::string_view text);

}  // namespace dsb::services::markdown
