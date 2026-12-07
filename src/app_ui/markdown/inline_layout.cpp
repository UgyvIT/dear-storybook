#include "markdown/inline_layout.h"

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/utf8.h"

namespace dsb::app_ui {
namespace {

enum class PieceKind { kWord, kSpace, kBreak };

// A word, a run of spaces or a hard break: bytes [begin, end) of one span's text.
struct Piece {
  PieceKind kind = PieceKind::kWord;
  std::size_t span = 0;
  std::size_t begin = 0;
  std::size_t end = 0;
};

// Every span's text cut into pieces, in order.
std::vector<Piece> Cut(std::span<const MdSpan> spans) {
  std::vector<Piece> pieces;
  for (std::size_t span = 0; span < spans.size(); ++span) {
    const std::string& text = spans[span].text;
    std::size_t begin = 0;
    while (begin < text.size()) {
      if (text[begin] == '\n') {
        pieces.push_back(
            {.kind = PieceKind::kBreak, .span = span, .begin = begin, .end = begin + 1});
        ++begin;
        continue;
      }
      const bool space = IsInlineSpace(text[begin]);
      std::size_t end = begin;
      while (end < text.size() && text[end] != '\n' && IsInlineSpace(text[end]) == space) {
        ++end;
      }
      pieces.push_back({.kind = space ? PieceKind::kSpace : PieceKind::kWord,
                        .span = span,
                        .begin = begin,
                        .end = end});
      begin = end;
    }
  }
  return pieces;
}

// Fills lines from left to right, one word (or space, or break) at a time.
class LineFiller {
 public:
  LineFiller(std::span<const MdSpan> spans, const InlineLayoutOptions& options,
             const MeasureText& measure)
      : spans_(spans), options_(&options), measure_(&measure) {}

  void Word(std::span<const Piece> fragments);
  void Space(const Piece& piece) {
    if (!lines_.empty() && !lines_.back().runs.empty()) {
      spaces_.push_back(piece);  // placed only if a word follows on the same line
    }
  }
  void Break() {
    Line();
    NewLine();
  }
  [[nodiscard]] std::vector<InlineLine> Take() { return std::move(lines_); }

 private:
  [[nodiscard]] std::string_view TextOf(const Piece& piece) const {
    return std::string_view(spans_[piece.span].text).substr(piece.begin, piece.end - piece.begin);
  }
  [[nodiscard]] float TextWidth(const Piece& piece) const {
    return (*measure_)(TextOf(piece), spans_[piece.span]);
  }
  [[nodiscard]] float LeadPad(const Piece& piece) const {
    return spans_[piece.span].style.code && piece.begin == 0 ? options_->code_padding : 0.0F;
  }
  [[nodiscard]] float TrailPad(const Piece& piece) const {
    const MdSpan& span = spans_[piece.span];
    return span.style.code && piece.end == span.text.size() ? options_->code_padding : 0.0F;
  }
  [[nodiscard]] float Width(const Piece& piece) const {
    return LeadPad(piece) + TextWidth(piece) + TrailPad(piece);
  }
  InlineLine& Line() {
    if (lines_.empty()) {
      lines_.emplace_back();
    }
    return lines_.back();
  }
  void NewLine() {
    lines_.emplace_back();
    pen_ = 0.0F;
    spaces_.clear();
  }
  void Place(const Piece& piece, float text_width);
  void PlaceLongWord(std::span<const Piece> fragments);
  [[nodiscard]] std::size_t FitPrefix(const Piece& piece, float room) const;

  std::span<const MdSpan> spans_;
  const InlineLayoutOptions* options_;
  const MeasureText* measure_;
  std::vector<InlineLine> lines_;
  std::vector<Piece> spaces_;  ///< Spaces since the last word on the current line.
  float pen_ = 0.0F;
};

void LineFiller::Word(std::span<const Piece> fragments) {
  float spaces = 0.0F;
  for (const Piece& space : spaces_) {
    spaces += Width(space);
  }
  std::vector<float> widths;
  float word = 0.0F;
  for (const Piece& fragment : fragments) {
    widths.push_back(TextWidth(fragment));
    word += LeadPad(fragment) + widths.back() + TrailPad(fragment);
  }
  if (!Line().runs.empty() && pen_ + spaces + word > options_->max_width) {
    NewLine();
  }
  for (const Piece& space : spaces_) {
    Place(space, TextWidth(space));
  }
  spaces_.clear();
  if (Line().runs.empty() && word > options_->max_width) {
    PlaceLongWord(fragments);
    return;
  }
  for (std::size_t i = 0; i < fragments.size(); ++i) {
    Place(fragments[i], widths[i]);
  }
}

void LineFiller::Place(const Piece& piece, float text_width) {
  InlineLine& line = Line();
  const float x = pen_ + LeadPad(piece);
  pen_ = x + text_width + TrailPad(piece);
  line.width = pen_;
  if (!line.runs.empty()) {
    PlacedRun& last = line.runs.back();
    if (last.span == piece.span && last.begin + last.length == piece.begin) {
      last.length += piece.end - piece.begin;
      last.width = x + text_width - last.x;
      return;
    }
  }
  line.runs.push_back({.span = piece.span,
                       .begin = piece.begin,
                       .length = piece.end - piece.begin,
                       .x = x,
                       .width = text_width});
}

std::size_t LineFiller::FitPrefix(const Piece& piece, float room) const {
  const std::string_view text = spans_[piece.span].text;
  std::size_t fits = piece.begin;
  std::size_t end = piece.begin;
  while (end < piece.end) {
    end += utf8::DecodeOne(text.substr(end)).length;
    const Piece prefix{.span = piece.span, .begin = piece.begin, .end = end};
    if (Width(prefix) > room) {
      break;
    }
    fits = end;
  }
  return fits;
}

void LineFiller::PlaceLongWord(std::span<const Piece> fragments) {
  for (const Piece& fragment : fragments) {
    Piece rest = fragment;
    while (rest.begin < rest.end) {
      std::size_t end = FitPrefix(rest, options_->max_width - pen_);
      if (end == rest.begin && !Line().runs.empty()) {
        NewLine();
        continue;
      }
      if (end == rest.begin) {  // one character wider than the line still has to go somewhere
        end += utf8::DecodeOne(std::string_view(spans_[rest.span].text).substr(end)).length;
      }
      const Piece part{.span = rest.span, .begin = rest.begin, .end = end};
      Place(part, TextWidth(part));
      rest.begin = end;
      if (rest.begin < rest.end) {
        NewLine();
      }
    }
  }
}

}  // namespace

std::vector<InlineLine> LayoutInline(std::span<const MdSpan> spans,
                                     const InlineLayoutOptions& options,
                                     const MeasureText& measure) {
  const std::vector<Piece> pieces = Cut(spans);
  LineFiller filler(spans, options, measure);
  std::size_t i = 0;
  while (i < pieces.size()) {
    switch (pieces[i].kind) {
      case PieceKind::kBreak:
        filler.Break();
        ++i;
        break;
      case PieceKind::kSpace:
        filler.Space(pieces[i]);
        ++i;
        break;
      case PieceKind::kWord: {
        // A word runs on across spans until a space or a break: "**bold**," does not break.
        std::size_t end = i;
        while (end < pieces.size() && pieces[end].kind == PieceKind::kWord) {
          ++end;
        }
        filler.Word(std::span(pieces).subspan(i, end - i));
        i = end;
        break;
      }
    }
  }
  return filler.Take();
}

}  // namespace dsb::app_ui
