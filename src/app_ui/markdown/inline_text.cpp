#include "markdown/inline_text.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <imgui_internal.h>

#include "markdown/inline_layout.h"
#include "theme/color.h"
#include "widgets/scopes.h"
#include "widgets/tooltip.h"

namespace dsb::app_ui {
namespace {

constexpr float kCodePadding = 5.0F;  // inside an inline code chip, before and after the code
constexpr float kChipRadius = 4.0F;
constexpr float kCodeScale = prose_size::kCode / prose_size::kBody;  // code is a size smaller
// Emphasis: the horizontal shift per pixel above the baseline, about 11 degrees.
constexpr float kSlant = 0.2F;
constexpr float kQuietUnderline = 0.45F;  // a link's underline until the mouse is over it

// A face at its final pixel size, with what putting it on a shared baseline needs.
struct Face {
  ImFont* font = nullptr;
  float size = 0.0F;  // pixels, the display scale applied
  float ascent = 0.0F;
};

Face Resolve(ImFont* font, float unscaled) {
  const FontScope scope(font, unscaled);
  ImFont* const current = ImGui::GetFont();
  const float size = ImGui::GetFontSize();
  return {.font = current, .size = size, .ascent = current->GetFontBaked(size)->Ascent};
}

// What drawing the runs of one block shares.
struct Pen {
  const Tokens* tokens = nullptr;
  const InlineLook* look = nullptr;
  Face plain;
  Face strong;
  Face code;
  float code_padding = 0.0F;  // pixels

  [[nodiscard]] const Face& FaceOf(const MdStyle& style) const {
    if (style.code) {
      return code;
    }
    return style.strong ? strong : plain;
  }
  [[nodiscard]] const ImVec4& ColorOf(const MdSpan& span) const {
    const bool marked = span.style.code || span.style.strong || !span.href.empty();
    return marked ? tokens->colors->text_primary : look->color;
  }
};

Pen MakePen(const Tokens& tokens, const InlineLook& look) {
  return {.tokens = &tokens,
          .look = &look,
          .plain = Resolve(look.font, look.size),
          .strong = Resolve(tokens.fonts.semibold, look.size),
          .code = Resolve(tokens.fonts.mono, look.size * kCodeScale),
          .code_padding = tokens.Px(kCodePadding)};
}

float Measure(const Face& face, std::string_view text) {
  return face.font->CalcTextSizeA(face.size, FLT_MAX, 0.0F, text.data(), text.data() + text.size())
      .x;
}

// Slants the vertices added since `first` about `baseline`.
void Slant(ImDrawList& list, int first, float baseline) {
  for (int i = first; i < list.VtxBuffer.Size; ++i) {
    ImDrawVert& vertex = list.VtxBuffer[i];
    vertex.pos.x += (baseline - vertex.pos.y) * kSlant;
  }
}

// The sunken chip behind inline code, with its padding where the span starts and ends.
void CodeChip(const Pen& pen, const MdSpan& span, const PlacedRun& run, float x, float top) {
  const Tokens& t = *pen.tokens;
  const float lead = run.begin == 0 ? pen.code_padding : 0.0F;
  const float trail = run.begin + run.length == span.text.size() ? pen.code_padding : 0.0F;
  const ImVec2 min(x - lead, top - t.Px(1.0F));
  const ImVec2 max(x + run.width + trail, top + pen.code.size + t.Px(1.0F));
  ImDrawList& list = *ImGui::GetWindowDrawList();
  list.AddRectFilled(min, max, ToU32(t.colors->bg_sunken), t.Px(kChipRadius));
  list.AddRect(min, max, ToU32(t.colors->border_subtle), t.Px(kChipRadius), t.Px(1.0F));
}

void DrawRun(const Pen& pen, const MdSpan& span, const PlacedRun& run, float x, float baseline) {
  const Face& face = pen.FaceOf(span.style);
  const float top = std::round(baseline - face.ascent);
  if (span.style.code) {
    CodeChip(pen, span, run, x, top);
  }
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const ImU32 color = ToU32(pen.ColorOf(span));
  const std::string_view text = std::string_view(span.text).substr(run.begin, run.length);
  const int first = list.VtxBuffer.Size;
  list.AddText(face.font, face.size, ImVec2(x, top), color, text.data(), text.data() + text.size());
  if (span.style.emphasis) {
    Slant(list, first, baseline);
  }
  if (span.style.strikethrough) {
    const float y = std::floor(baseline - (face.ascent * 0.3F)) + 0.5F;
    list.AddLine(ImVec2(x, y), ImVec2(x + run.width, y), color, pen.tokens->Px(1.0F));
  }
}

// Web and mail links open in the system's handler; anything else (a relative path, another
// scheme) has nowhere sensible to go from a docs page.
void OpenLink(const std::string& href) {
  const std::string url = href.starts_with("www.") ? "https://" + href : href;
  if (!url.starts_with("https://") && !url.starts_with("http://") && !url.starts_with("mailto:")) {
    return;
  }
  const ImGuiPlatformIO& io = ImGui::GetPlatformIO();
  if (io.Platform_OpenInShellFn != nullptr) {
    static_cast<void>(io.Platform_OpenInShellFn(ImGui::GetCurrentContext(), url.c_str()));
  }
}

// The run of a link as a button: the hand cursor, the target as a tooltip, a click opens it.
// Returns whether the mouse is over it.
bool LinkButton(const Tokens& tokens, const std::string& href, ImVec2 min, ImVec2 size, int id) {
  ImGui::SetCursorScreenPos(min);
  const IdScope scope(id);
  if (ImGui::InvisibleButton("##link", size, ImGuiButtonFlags_EnableNav)) {
    OpenLink(href);
  }
  ImGui::RenderNavCursor(ImRect(min, ImVec2(min.x + size.x, min.y + size.y)), ImGui::GetItemID());
  const bool hovered = ImGui::IsItemHovered();
  if (hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  static_cast<void>(ItemTooltip(tokens, href));
  return hovered;
}

void Underline(const Pen& pen, const PlacedRun& run, float x, float baseline, bool hovered) {
  const Tokens& t = *pen.tokens;
  const float y = std::floor(baseline + t.Px(2.0F)) + 0.5F;
  const ImVec4& primary = t.colors->text_primary;
  ImGui::GetWindowDrawList()->AddLine(
      ImVec2(x, y), ImVec2(x + run.width, y),
      ToU32(hovered ? primary : WithAlpha(primary, kQuietUnderline)), t.Px(1.0F));
}

}  // namespace

void InlineText(const Tokens& tokens, std::span<const MdSpan> spans, const InlineLook& look,
                float width) {
  const Pen pen = MakePen(tokens, look);
  const std::vector<InlineLine> lines =
      LayoutInline(spans, {.max_width = width, .code_padding = pen.code_padding},
                   [&pen](std::string_view text, const MdSpan& span) {
                     return Measure(pen.FaceOf(span.style), text);
                   });
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float line_height = std::round(tokens.Px(look.line_height));
  // Plain text sits in the middle of its line; every face shares its baseline.
  const float baseline = std::round(((line_height - pen.plain.size) * 0.5F) + pen.plain.ascent);
  float content_width = 0.0F;
  int links = 0;
  for (std::size_t i = 0; i < lines.size(); ++i) {
    const float top = origin.y + (static_cast<float>(i) * line_height);
    for (const PlacedRun& run : lines[i].runs) {
      const MdSpan& span = spans[run.span];
      const float x = origin.x + run.x;
      DrawRun(pen, span, run, x, top + baseline);
      if (!span.href.empty()) {
        const bool hovered =
            LinkButton(tokens, span.href, ImVec2(x, top), ImVec2(run.width, line_height), links++);
        Underline(pen, run, x, top + baseline, hovered);
      }
    }
    content_width = std::max(content_width, lines[i].width);
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(
      ImVec2(std::max(content_width, 1.0F), static_cast<float>(lines.size()) * line_height));
}

TextExtent MeasureInline(const Tokens& tokens, std::span<const MdSpan> spans,
                         const InlineLook& look) {
  const Pen pen = MakePen(tokens, look);
  TextExtent extent;
  for (const InlineLine& line :
       LayoutInline(spans, {.max_width = FLT_MAX, .code_padding = pen.code_padding},
                    [&pen](std::string_view text, const MdSpan& span) {
                      return Measure(pen.FaceOf(span.style), text);
                    })) {
    extent.line = std::max(extent.line, line.width);
  }
  // A word grows across spans until a space, a tab or a line break ends it; inline code keeps
  // room for its chip at both ends.
  float word = 0.0F;
  for (const MdSpan& span : spans) {
    const Face& face = pen.FaceOf(span.style);
    const float chip = span.style.code ? pen.code_padding : 0.0F;
    const std::string_view text = span.text;
    word += chip;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= text.size(); ++i) {
      if (i < text.size() && !IsInlineSpace(text[i]) && text[i] != '\n') {
        continue;
      }
      word += Measure(face, text.substr(start, i - start));
      if (i < text.size()) {
        extent.word = std::max(extent.word, word);
        word = 0.0F;
      }
      start = i + 1;
    }
    word += chip;
  }
  extent.word = std::max(extent.word, word);
  extent.line = std::max(extent.line, extent.word);
  return extent;
}

}  // namespace dsb::app_ui
