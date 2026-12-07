#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <md4c.h>

#include "markdown/md_document.h"

namespace dsb::app_ui {

/// Collects md4c's callbacks into an MdDocument (see ParseMarkdown). md4c reports a tree
/// (enter, text, leave); the builder keeps just enough of the path to flatten it: the open
/// lists and quotes, the styles in force, and the block that receives inline text.
class MdBuilder {
 public:
  /// The document built so far.
  [[nodiscard]] MdDocument Take() { return std::move(document_); }

  void EnterBlock(MD_BLOCKTYPE type, const void* detail);
  void LeaveBlock(MD_BLOCKTYPE type);
  void EnterSpan(MD_SPANTYPE type, const void* detail);
  void LeaveSpan(MD_SPANTYPE type);
  void Text(MD_TEXTTYPE type, std::string_view text);

 private:
  struct List {
    bool ordered = false;
    unsigned next = 1;  ///< The number of the next item of an ordered list.
  };

  MdBlock& Open(MdBlockKind kind);
  /// The counter of the open spans of a style; null for spans that are no style.
  int* StyleDepth(MD_SPANTYPE type);
  void EnterParagraph();
  void EnterTableBlock(MD_BLOCKTYPE type);
  void Close() { open_.reset(); }
  /// Where inline text goes now; text outside any block (after a nested list, say) opens a
  /// paragraph for itself.
  std::vector<MdSpan>& Target();
  void Append(std::string_view text);

  MdDocument document_;
  std::vector<List> lists_;
  int quotes_ = 0;
  /// Of the quotes open now, how many (outermost first) the last block opened is in too.
  int shared_quotes_ = 0;
  std::optional<std::size_t> open_;  ///< The block receiving text.
  bool item_waits_ = false;          ///< An item whose first paragraph has not started yet.
  bool in_table_head_ = false;
  int strong_ = 0;
  int emphasis_ = 0;
  int code_ = 0;
  int strikethrough_ = 0;
  std::vector<std::string> links_;  ///< Targets of the open links; the innermost applies.
};

}  // namespace dsb::app_ui
