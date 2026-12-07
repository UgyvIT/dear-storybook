#include "markdown/md_builder.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/utf8.h"

#include "markdown/md_entities.h"

namespace dsb::app_ui {
namespace {

// An attribute (a link's target, a fence's language) as plain text, references decoded.
std::string AttributeText(const MD_ATTRIBUTE& attribute) {
  std::string text;
  if (attribute.size == 0 || attribute.substr_offsets == nullptr) {
    return text;  // an indented code block's language is all zeros
  }
  for (std::size_t i = 0; attribute.substr_offsets[i] < attribute.size; ++i) {
    const MD_OFFSET begin = attribute.substr_offsets[i];
    const std::string_view piece(attribute.text + begin, attribute.substr_offsets[i + 1] - begin);
    switch (attribute.substr_types[i]) {
      case MD_TEXT_ENTITY:
        text += DecodeEntity(piece);
        break;
      case MD_TEXT_NULLCHAR:
        utf8::AppendEncoded(text, utf8::kReplacementCharacter);
        break;
      default:
        text += piece;
        break;
    }
  }
  return text;
}

}  // namespace

MdBlock& MdBuilder::Open(MdBlockKind kind) {
  MdBlock& block = document_.blocks.emplace_back();
  block.kind = kind;
  block.list_depth = static_cast<int>(lists_.size());
  block.quote_depth = quotes_;
  block.shared_quotes = shared_quotes_;
  shared_quotes_ = quotes_;
  open_ = document_.blocks.size() - 1;
  return block;
}

void MdBuilder::EnterParagraph() {
  // A loose list wraps an item's text in a paragraph: it belongs to the item itself, so the
  // bullet and the text share a line. Later paragraphs continue the item, indented like it.
  if (item_waits_ && open_ && document_.blocks[*open_].spans.empty()) {
    item_waits_ = false;
    return;
  }
  Open(MdBlockKind::kParagraph);
}

void MdBuilder::EnterTableBlock(MD_BLOCKTYPE type) {
  if (!open_) {
    return;  // md4c reports the parts of a table only inside the table
  }
  MdBlock& table = document_.blocks[*open_];
  switch (type) {
    case MD_BLOCK_THEAD:
      in_table_head_ = true;
      break;
    case MD_BLOCK_TBODY:
      in_table_head_ = false;
      break;
    case MD_BLOCK_TR:
      table.rows.emplace_back();
      table.header_rows += in_table_head_ ? 1 : 0;
      break;
    default:  // MD_BLOCK_TH, MD_BLOCK_TD
      table.rows.back().emplace_back();
      break;
  }
}

void MdBuilder::EnterBlock(MD_BLOCKTYPE type, const void* detail) {
  switch (type) {
    case MD_BLOCK_DOC:
      break;
    case MD_BLOCK_QUOTE:
      ++quotes_;
      Close();
      break;
    case MD_BLOCK_UL:
      lists_.push_back({.ordered = false});
      Close();
      break;
    case MD_BLOCK_OL:
      lists_.push_back(
          {.ordered = true, .next = static_cast<const MD_BLOCK_OL_DETAIL*>(detail)->start});
      Close();
      break;
    case MD_BLOCK_LI: {
      List& list = lists_.back();
      MdBlock& item = Open(MdBlockKind::kListItem);
      if (list.ordered) {
        item.number = list.next++;
      }
      item_waits_ = true;
      break;
    }
    case MD_BLOCK_HR:
      Open(MdBlockKind::kRule);
      Close();
      break;
    case MD_BLOCK_H:
      Open(MdBlockKind::kHeading).level =
          static_cast<int>(static_cast<const MD_BLOCK_H_DETAIL*>(detail)->level);
      break;
    case MD_BLOCK_CODE:
      Open(MdBlockKind::kCode).language =
          AttributeText(static_cast<const MD_BLOCK_CODE_DETAIL*>(detail)->lang);
      break;
    case MD_BLOCK_TABLE:
      Open(MdBlockKind::kTable);
      break;
    case MD_BLOCK_THEAD:
    case MD_BLOCK_TBODY:
    case MD_BLOCK_TR:
    case MD_BLOCK_TH:
    case MD_BLOCK_TD:
      EnterTableBlock(type);
      break;
    default:  // MD_BLOCK_P, and MD_BLOCK_HTML, which the dialect turns off
      EnterParagraph();
      break;
  }
}

void MdBuilder::LeaveBlock(MD_BLOCKTYPE type) {
  switch (type) {
    case MD_BLOCK_QUOTE:
      --quotes_;
      shared_quotes_ = std::min(shared_quotes_, quotes_);
      Close();
      break;
    case MD_BLOCK_UL:
    case MD_BLOCK_OL:
      lists_.pop_back();
      Close();
      break;
    case MD_BLOCK_CODE:
      if (open_ && document_.blocks[*open_].code.ends_with('\n')) {
        document_.blocks[*open_].code.pop_back();
      }
      Close();
      break;
    case MD_BLOCK_LI:
    case MD_BLOCK_H:
    case MD_BLOCK_P:
    case MD_BLOCK_HTML:
    case MD_BLOCK_TABLE:
      item_waits_ = false;
      Close();
      break;
    default:  // the document and the parts of a table
      break;
  }
}

int* MdBuilder::StyleDepth(MD_SPANTYPE type) {
  switch (type) {
    case MD_SPAN_STRONG:
      return &strong_;
    case MD_SPAN_EM:
      return &emphasis_;
    case MD_SPAN_CODE:
      return &code_;
    case MD_SPAN_DEL:
      return &strikethrough_;
    default:  // links have targets, not depths; an image's text is its alternative text
      return nullptr;
  }
}

void MdBuilder::EnterSpan(MD_SPANTYPE type, const void* detail) {
  if (int* depth = StyleDepth(type); depth != nullptr) {
    ++*depth;
  } else if (type == MD_SPAN_A) {
    links_.push_back(AttributeText(static_cast<const MD_SPAN_A_DETAIL*>(detail)->href));
  }
}

void MdBuilder::LeaveSpan(MD_SPANTYPE type) {
  if (int* depth = StyleDepth(type); depth != nullptr) {
    --*depth;
  } else if (type == MD_SPAN_A) {
    links_.pop_back();
  }
}

std::vector<MdSpan>& MdBuilder::Target() {
  MdBlock& block = open_ ? document_.blocks[*open_] : Open(MdBlockKind::kParagraph);
  return block.kind == MdBlockKind::kTable ? block.rows.back().back() : block.spans;
}

void MdBuilder::Append(std::string_view text) {
  if (open_ && document_.blocks[*open_].kind == MdBlockKind::kCode) {
    document_.blocks[*open_].code += text;
    return;
  }
  std::vector<MdSpan>& spans = Target();
  const MdStyle style{.strong = strong_ > 0,
                      .emphasis = emphasis_ > 0,
                      .code = code_ > 0,
                      .strikethrough = strikethrough_ > 0};
  const std::string_view href = links_.empty() ? std::string_view() : links_.back();
  // md4c reports text in pieces (around references, at line ends): runs of one style merge.
  if (!spans.empty() && spans.back().style == style && spans.back().href == href) {
    spans.back().text += text;
    return;
  }
  spans.push_back({.text = std::string(text), .style = style, .href = std::string(href)});
}

void MdBuilder::Text(MD_TEXTTYPE type, std::string_view text) {
  switch (type) {
    case MD_TEXT_NULLCHAR: {
      std::string replacement;
      utf8::AppendEncoded(replacement, utf8::kReplacementCharacter);
      Append(replacement);
      break;
    }
    case MD_TEXT_BR:
      Append("\n");
      break;
    case MD_TEXT_SOFTBR:
      Append(" ");
      break;
    case MD_TEXT_ENTITY:
      Append(DecodeEntity(text));
      break;
    default:  // normal text, code, raw HTML shown as text
      Append(text);
      break;
  }
}

}  // namespace dsb::app_ui
