#pragma once

#include <span>

#include <imgui.h>

#include "markdown/md_document.h"
#include "theme/tokens.h"
#include "widgets/wide_table.h"

namespace dsb::app_ui {

/// How a block's inline text looks. The styles of its runs derive from it: strong text in
/// SemiBold, inline code in the monospace face a size smaller, both in the primary colour, as
/// are links.
struct InlineLook {
  ImFont* font = nullptr;  ///< The face of plain text: regular for body, SemiBold for headings.
  float size = type_size::kBody;  ///< Unscaled pixels.
  ImVec4 color{};                 ///< Plain text.
  float line_height = 22.0F;      ///< Unscaled pixels: the leading that keeps prose readable.
};

/// Draws `spans` from the cursor, wrapped at `width`, and moves the cursor below them as one
/// item. Inline code sits on a small sunken chip; links are underlined, show their target as a
/// tooltip and open web and mail links in the system's handler when clicked. Emphasis is
/// slanted by hand, as the workbench carries no italic face.
void InlineText(const Tokens& tokens, std::span<const MdSpan> spans, const InlineLook& look,
                float width);

/// How wide `spans` are as InlineText draws them: their widest line unwrapped, and their widest
/// word, which may run across spans ("**bold**,").
[[nodiscard]] TextExtent MeasureInline(const Tokens& tokens, std::span<const MdSpan> spans,
                                       const InlineLook& look);

}  // namespace dsb::app_ui
