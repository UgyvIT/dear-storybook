#include "markdown/markdown_view.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

#include <imgui.h>

#include "dsb/base/strings.h"

#include "markdown/md_blocks.h"
#include "markdown/md_parser.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {

bool IsCppLanguage(std::string_view language) noexcept {
  constexpr std::array<std::string_view, 6> kNames{"cpp", "c++", "cxx", "c", "h", "hpp"};
  return std::ranges::any_of(
      kNames, [language](std::string_view name) { return EqualsIgnoreCaseAscii(language, name); });
}

void MarkdownView::SetSource(std::string_view markdown) {
  if (markdown == source_) {
    return;
  }
  source_ = std::string(markdown);
  document_ = ParseMarkdown(source_);
  highlights_.assign(document_.blocks.size(), {});
  for (std::size_t i = 0; i < document_.blocks.size(); ++i) {
    const MdBlock& block = document_.blocks[i];
    if (block.kind != MdBlockKind::kCode) {
      continue;
    }
    if (IsCppLanguage(block.language)) {
      highlights_[i] = HighlightCpp(block.code);
    } else if (EqualsIgnoreCaseAscii(block.language, "json")) {
      highlights_[i] = HighlightJson(block.code);
    }
  }
}

void MarkdownView::Draw(const Tokens& tokens, float width) const {
  const float left = ImGui::GetCursorScreenPos().x;
  float y = ImGui::GetCursorScreenPos().y;
  const MdBlock* previous = nullptr;
  for (std::size_t i = 0; i < document_.blocks.size(); ++i) {
    const MdBlock& block = document_.blocks[i];
    const float gap = previous == nullptr
                          ? 0.0F
                          : tokens.Px(std::max(MarginsOf(*previous).bottom, MarginsOf(block).top));
    const float top = y + gap;
    const float indent = tokens.Px(IndentOf(block));
    ImGui::SetCursorScreenPos(ImVec2(left + indent, top));
    {
      const IdScope id(static_cast<int>(i));
      DrawBlock(tokens, block, highlights_[i], std::max(width - indent, 1.0F));
    }
    const float bottom = ImGui::GetItemRectMax().y;
    if (block.quote_depth > 0) {
      DrawQuoteBars(tokens, block, left, y, top, bottom);
    }
    y = bottom;
    previous = &block;
  }
}

}  // namespace dsb::app_ui
