#pragma once

// The block model of a Markdown document as the Docs panel draws it: a flat list of blocks,
// each holding its inline text as styled runs. Flat, because the panel lays blocks out from top
// to bottom; the nesting that matters for drawing survives as numbers (the lists that indent a
// block, the quotes that put a bar beside it).

#include <optional>
#include <string>
#include <vector>

namespace dsb::app_ui {

/// How a run of inline text is styled. Markdown nests styles ("**bold `code`**"), so a run
/// carries every style that applies to it.
struct MdStyle {
  bool strong = false;
  bool emphasis = false;
  bool code = false;  ///< Inline code: monospace on a sunken chip.
  bool strikethrough = false;

  bool operator==(const MdStyle&) const = default;
};

/// A run of inline text in one style. Inside a link, `href` is the link's target. A hard line
/// break is a "\n" in the text; soft breaks are spaces, as the text reflows anyway.
struct MdSpan {
  std::string text;
  MdStyle style{};
  std::string href{};

  bool operator==(const MdSpan&) const = default;
};

enum class MdBlockKind {
  kHeading,    ///< `level` 1 to 6, the text in `spans`.
  kParagraph,  ///< The text in `spans`.
  kListItem,   ///< The item's first paragraph in `spans`; `number` in ordered lists.
  kCode,       ///< `code` verbatim, `language` from the fence's info string.
  kRule,       ///< A thematic break ("---").
  kTable,      ///< `rows` of cells; the first `header_rows` rows are the header.
};

/// The inline text of one table cell.
using MdCell = std::vector<MdSpan>;

struct MdBlock {
  MdBlockKind kind = MdBlockKind::kParagraph;
  std::vector<MdSpan> spans{};
  int level = 0;  ///< Headings: 1 to 6.
  /// The lists around the block: 1 for an item of a top-level list and for the paragraphs and
  /// code that continue it, 2 inside a nested list. The block is indented by it.
  int list_depth = 0;
  int quote_depth = 0;  ///< The block quotes around the block.
  /// How many of those quotes, outermost first, hold the previous block too: their bars run on
  /// from its bars. A quote that a blank line ended and a ">" began again is another quote.
  int shared_quotes = 0;
  std::optional<unsigned> number;  ///< Items of ordered lists: the item's number.
  std::string code{};              ///< Code blocks: the lines, without the final line end.
  std::string language{};          ///< Code blocks: "cpp" for a ```cpp fence; may be empty.
  std::vector<std::vector<MdCell>> rows{};
  int header_rows = 0;

  bool operator==(const MdBlock&) const = default;
};

struct MdDocument {
  std::vector<MdBlock> blocks{};

  bool operator==(const MdDocument&) const = default;
};

}  // namespace dsb::app_ui
