#include "panels/code_block.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "theme/color.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr ImVec2 kPadding{12.0F, 10.0F};
constexpr float kGutterGap = 16.0F;   // between the line numbers and the code
constexpr float kLineSpacing = 1.4F;  // a line's height for the font's size: room to read

// The height of one line of code: the font's size and the room above and below it.
float CodeLineHeight() {
  return std::round(ImGui::GetFontSize() * kLineSpacing);
}

// How far a line's text sits below the line's top, so that it is centred in the line.
float TextOffset() {
  return std::round((CodeLineHeight() - ImGui::GetFontSize()) * 0.5F);
}

// The lines of `text` without their line ends; a final line end starts no empty line.
std::vector<std::string_view> Lines(std::string_view text) {
  std::vector<std::string_view> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    lines.push_back(text.substr(start, end == std::string_view::npos ? end : end - start));
    if (end == std::string_view::npos) {
      break;
    }
    start = end + 1;
  }
  if (lines.empty()) {
    lines.emplace_back();
  }
  return lines;
}

float TextWidth(std::string_view text) {
  return ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;
}

// Draws the spans of `text` from `origin` on, starting a new line at every line end.
void DrawSpans(ImDrawList& list, const Palette& p, std::string_view text,
               std::span<const Token> spans, ImVec2 origin, float line_height) {
  ImVec2 pen = origin;
  for (const Token& token : spans) {
    const ImU32 color = ToU32(TokenColor(p, token.kind));
    std::string_view rest = text.substr(token.begin, token.length);
    while (!rest.empty()) {
      const std::size_t end = rest.find('\n');
      const std::string_view piece = rest.substr(0, end);
      list.AddText(pen, color, piece.data(), piece.data() + piece.size());
      pen.x += TextWidth(piece);
      if (end == std::string_view::npos) {
        break;
      }
      pen = ImVec2(origin.x, pen.y + line_height);
      rest.remove_prefix(end + 1);
    }
  }
}

void DrawPlain(ImDrawList& list, const Palette& p, std::span<const std::string_view> lines,
               ImVec2 origin, float line_height) {
  ImVec2 pen = origin;
  for (const std::string_view line : lines) {
    list.AddText(pen, ToU32(p.text_primary), line.data(), line.data() + line.size());
    pen.y += line_height;
  }
}

// The numbers 1 to `count`, right-aligned in a column `width` wide.
void DrawLineNumbers(ImDrawList& list, const Palette& p, std::size_t count, ImVec2 origin,
                     float width, float line_height) {
  for (std::size_t line = 1; line <= count; ++line) {
    const std::string number = std::to_string(line);
    list.AddText(ImVec2(origin.x + width - TextWidth(number),
                        origin.y + (static_cast<float>(line - 1) * line_height)),
                 ToU32(p.text_muted), number.c_str());
  }
}

// What a box holds: its lines, the gutter before them and the size they take.
struct Layout {
  std::vector<std::string_view> lines;
  float gutter = 0.0F;
  ImVec2 content{};
  bool wrapped = false;
  bool scrolls = false;  ///< Wider than the box: a horizontal scrollbar takes room under it.
};

Layout Measure(const Tokens& tokens, std::string_view text, bool wrap, bool line_numbers,
               float inner_width) {
  Layout layout{.lines = Lines(text), .wrapped = wrap};
  if (wrap) {
    layout.content =
        ImVec2(inner_width,
               ImGui::CalcTextSize(text.data(), text.data() + text.size(), false, inner_width).y);
    return layout;
  }
  float code_width = 0.0F;
  for (const std::string_view line : layout.lines) {
    code_width = std::max(code_width, TextWidth(line));
  }
  layout.gutter =
      line_numbers ? TextWidth(std::to_string(layout.lines.size())) + tokens.Px(kGutterGap) : 0.0F;
  layout.content = ImVec2(layout.gutter + code_width,
                          CodeLineHeight() * static_cast<float>(layout.lines.size()));
  layout.scrolls = layout.content.x > inner_width;
  return layout;
}

}  // namespace

const ImVec4& TokenColor(const Palette& palette, TokenClass kind) noexcept {
  switch (kind) {
    case TokenClass::kKeyword:
      return palette.text_primary;
    case TokenClass::kType:
      return palette.info;
    case TokenClass::kString:
      return palette.success;
    case TokenClass::kNumber:
      return palette.warning;
    case TokenClass::kComment:
    case TokenClass::kPunctuation:
      return palette.text_muted;
    case TokenClass::kPlain:
      break;
  }
  return palette.text_secondary;
}

void CodeBlock(const Tokens& tokens, const char* id, std::string_view text,
               std::span<const Token> spans, const CodeBlockOptions& options) {
  const Palette& p = *tokens.colors;
  const FontScope mono(tokens.fonts.mono, options.font_size);
  const ImVec2 padding(tokens.Px(kPadding.x), tokens.Px(kPadding.y));
  const float width = options.width > 0.0F ? options.width : ImGui::GetContentRegionAvail().x;
  const Layout layout = Measure(tokens, text, options.wrap && spans.empty(), options.line_numbers,
                                width - (2.0F * padding.x));
  const float height = layout.content.y + (2.0F * padding.y)
                       + (layout.scrolls ? ImGui::GetStyle().ScrollbarSize : 0.0F);

  const ColorScope colors({{ImGuiCol_ChildBg, p.bg_sunken}, {ImGuiCol_Border, p.border_subtle}});
  const StyleScope rounding(ImGuiStyleVar_ChildRounding, tokens.Px(metrics::kRadiusPanel));
  const StyleScope window_padding(ImGuiStyleVar_WindowPadding, padding);
  if (ImGui::BeginChild(id, ImVec2(width, height),
                        ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                        ImGuiWindowFlags_HorizontalScrollbar)) {
    const ImVec2 box = ImGui::GetCursorScreenPos();
    ImDrawList& list = *ImGui::GetWindowDrawList();
    if (layout.wrapped) {  // a command line: ImGui wraps it at the font's own line height
      list.AddText(ImGui::GetFont(), ImGui::GetFontSize(), box, ToU32(p.text_primary), text.data(),
                   text.data() + text.size(), layout.content.x);
    } else {
      const float line_height = CodeLineHeight();
      const ImVec2 origin(box.x, box.y + TextOffset());
      const ImVec2 code(origin.x + layout.gutter, origin.y);
      if (spans.empty()) {
        DrawPlain(list, p, layout.lines, code, line_height);
      } else {
        DrawSpans(list, p, text, spans, code, line_height);
      }
      if (options.line_numbers) {
        DrawLineNumbers(list, p, layout.lines.size(), origin, layout.gutter - tokens.Px(kGutterGap),
                        line_height);
      }
    }
    ImGui::Dummy(layout.content);  // the scroll range
  }
  ImGui::EndChild();
}

}  // namespace dsb::app_ui
