#pragma once

#include <string_view>

#include "markdown/md_document.h"

namespace dsb::app_ui {

/// Parses `markdown` into blocks. The dialect is CommonMark with GitHub's tables,
/// strikethrough and bare URL links. Raw HTML stays text: the panel draws Markdown, it is no
/// browser. Images show their alternative text, and character references ("&amp;", "&#169;")
/// are decoded where they are common in docs; others stay as written. Never fails: any text is
/// some Markdown document.
[[nodiscard]] MdDocument ParseMarkdown(std::string_view markdown);

}  // namespace dsb::app_ui
