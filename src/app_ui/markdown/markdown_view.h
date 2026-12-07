#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "markdown/md_document.h"
#include "panels/cpp_highlighter.h"
#include "theme/tokens.h"

namespace dsb::app_ui {

/// A Markdown document drawn in the prose type of the Docs tab (prose_size): headings at 36, 28
/// and 24 px in SemiBold, body text at 21 px with generous leading, inline code in monospace on
/// a sunken chip, fenced code in a code block (C++ and JSON highlighted as in the Code panel),
/// lists, quotes, rules and tables. The Docs panel shows component and story docs with it.
///
/// Parsing and highlighting happen when the text changes, not when it is drawn, so a panel
/// may hand over its text every frame.
class MarkdownView {
 public:
  /// Shows `markdown` from now on; parses it only when it differs from the current text.
  void SetSource(std::string_view markdown);

  [[nodiscard]] const std::string& Source() const noexcept { return source_; }
  [[nodiscard]] const MdDocument& Document() const noexcept { return document_; }
  /// No blocks: blank or no text.
  [[nodiscard]] bool Empty() const noexcept { return document_.blocks.empty(); }

  /// Draws the document from the cursor, `width` pixels wide, and leaves the cursor below it.
  /// Its ImGui ids are the blocks' indices: two views in one window each need an ID scope of
  /// their own, or their code boxes, links and tables clash.
  void Draw(const Tokens& tokens, float width) const;

 private:
  std::string source_;
  MdDocument document_;
  std::vector<std::vector<Token>> highlights_;  ///< Per block: the colours of its code.
};

/// Whether code fenced as `language` is coloured as C++ ("cpp", "c++", "cxx", "c", "h", "hpp").
[[nodiscard]] bool IsCppLanguage(std::string_view language) noexcept;

}  // namespace dsb::app_ui
