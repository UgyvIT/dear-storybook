#include "widgets/empty_state.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "theme/color.h"
#include "widgets/icon_button.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr float kMaxWidth = 360.0F;
constexpr float kIconSize = 32.0F;
constexpr float kGap = 8.0F;
constexpr float kCodePadding = 10.0F;

// The sections in order, so measuring and drawing walk the same list.
enum class Part { kIcon, kTitle, kBody, kAction, kCode };

struct Layout {
  float width = 0.0F;   ///< The text column.
  float height = 0.0F;  ///< Everything, gaps included.
};

void Font(const Tokens& t, Part part, std::optional<FontScope>& scope) {
  switch (part) {
    case Part::kIcon:
      scope.emplace(t.fonts.regular, kIconSize);
      return;
    case Part::kTitle:
      scope.emplace(t.fonts.semibold, type_size::kHeading3);
      return;
    case Part::kCode:
      scope.emplace(t.fonts.mono, type_size::kMono);
      return;
    case Part::kBody:
    case Part::kAction:
      scope.emplace(t.fonts.regular, type_size::kBody);
      return;
  }
}

std::string_view TextOf(const EmptyStateContent& c, Part part, const std::string& icon) {
  switch (part) {
    case Part::kIcon:
      return c.icon == 0 ? std::string_view() : std::string_view(icon);
    case Part::kTitle:
      return c.title;
    case Part::kBody:
      return c.body;
    case Part::kAction:
      return c.action;
    case Part::kCode:
      return c.code;
  }
  return {};
}

ImVec2 Measure(std::string_view text, float wrap) {
  return ImGui::CalcTextSize(text.data(), text.data() + text.size(), false, wrap);
}

// Each line of `text`, wrapped at `width`, centred on `centre_x`; returns the height used.
float CentredLines(std::string_view text, float centre_x, float top, float width,
                   const ImVec4& color) {
  ImFont* font = ImGui::GetFont();
  const float size = ImGui::GetFontSize();
  const char* line = text.data();
  const char* const end = text.data() + text.size();
  float y = top;
  while (line < end) {
    const char* wrap = font->CalcWordWrapPosition(size, line, end, width);
    if (wrap == line && *line != '\n') {
      ++wrap;  // a word wider than the column still moves on
    }
    const float line_width =
        Measure(std::string_view(line, static_cast<std::size_t>(wrap - line)), -1.0F).x;
    ImGui::GetWindowDrawList()->AddText(ImVec2(std::round(centre_x - (line_width * 0.5F)), y),
                                        ToU32(color), line, wrap);
    y += size;
    line = wrap;
    // The blanks the line broke at and the one line break that ended it: a further break is a
    // blank line of its own, as CalcTextSize measures it.
    bool broken = false;
    while (line < end && (*line == ' ' || (*line == '\n' && !broken))) {
      broken = broken || *line == '\n';
      ++line;
    }
  }
  return y - top;
}

constexpr std::array kParts{Part::kIcon, Part::kTitle, Part::kBody, Part::kAction, Part::kCode};

// The title and the body wrap at the column; the icon, the link and the snippet do not.
bool Wraps(Part part) {
  return part == Part::kTitle || part == Part::kBody;
}

float PartHeight(const Tokens& t, Part part, std::string_view text, float width) {
  std::optional<FontScope> font;
  Font(t, part, font);
  if (part == Part::kCode) {
    return Measure(text, -1.0F).y + (2.0F * t.Px(kCodePadding));
  }
  return Measure(text, Wraps(part) ? width : -1.0F).y;
}

Layout Measure(const Tokens& t, const EmptyStateContent& c, const std::string& icon) {
  Layout layout;
  layout.width = std::min(ImGui::GetContentRegionAvail().x, t.Px(kMaxWidth));
  int parts = 0;
  for (const Part part : kParts) {
    const std::string_view text = TextOf(c, part, icon);
    if (!text.empty()) {
      layout.height += PartHeight(t, part, text, layout.width);
      ++parts;
    }
  }
  layout.height += static_cast<float>(std::max(parts - 1, 0)) * t.Px(kGap);
  return layout;
}

// The action as a link centred on `centre_x`; returns whether it was clicked.
bool Action(std::string_view text, float centre_x, float top) {
  const float width = Measure(text, -1.0F).x;
  ImGui::SetCursorScreenPos(ImVec2(std::round(centre_x - (width * 0.5F)), top));
  const std::string label(text);
  return ImGui::TextLink(label.c_str());
}

void Code(const Tokens& t, std::string_view code, float centre_x, float top, float width) {
  const Palette& p = *t.colors;
  const float height = PartHeight(t, Part::kCode, code, width);
  const ImVec2 min(std::round(centre_x - (width * 0.5F)), top);
  const ImVec2 max(min.x + width, top + height);
  ImDrawList& list = *ImGui::GetWindowDrawList();
  list.AddRectFilled(min, max, ToU32(p.bg_sunken), t.Px(metrics::kRadiusPanel));
  list.AddRect(min, max, ToU32(p.border_subtle), t.Px(metrics::kRadiusPanel), t.Px(1.0F));
  list.PushClipRect(min, max, true);  // long lines end at the box
  list.AddText(ImVec2(min.x + t.Px(kCodePadding), min.y + t.Px(kCodePadding)),
               ToU32(p.text_primary), code.data(), code.data() + code.size());
  list.PopClipRect();
  // The copy button needs the body font, which carries the icons at body size.
  const FontScope font(t.fonts.regular, type_size::kBody);
  const float side = ImGui::GetFrameHeight();
  ImGui::SetCursorScreenPos(ImVec2(max.x - side - t.Px(4.0F), min.y + t.Px(4.0F)));
  if (IconButton(t, "copy", icons::kCopy, {.tooltip = "Copy"})) {
    const std::string text(code);
    ImGui::SetClipboardText(text.c_str());
  }
}

// Draws one part with its top at `top`; returns whether the action link was clicked.
bool DrawPart(const Tokens& t, Part part, std::string_view text, float centre_x, float top,
              float width) {
  const Palette& p = *t.colors;
  switch (part) {
    case Part::kIcon:
      CentredLines(text, centre_x, top, width, p.text_muted);
      return false;
    case Part::kTitle:
      CentredLines(text, centre_x, top, width, p.text_primary);
      return false;
    case Part::kBody:
      CentredLines(text, centre_x, top, width, p.text_secondary);
      return false;
    case Part::kAction:
      return Action(text, centre_x, top);
    case Part::kCode:
      Code(t, text, centre_x, top, width);
      return false;
  }
  return false;
}

}  // namespace

bool EmptyState(const Tokens& tokens, const EmptyStateContent& content) {
  const IdScope scope("empty-state");
  const std::string icon = content.icon == 0 ? std::string() : assets::IconUtf8(content.icon);
  const Layout layout = Measure(tokens, content, icon);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const ImVec2 avail = ImGui::GetContentRegionAvail();
  const float centre_x = origin.x + (avail.x * 0.5F);
  float y = std::round(origin.y + std::max(0.0F, (avail.y - layout.height) * 0.5F));
  bool clicked = false;
  for (const Part part : kParts) {
    const std::string_view text = TextOf(content, part, icon);
    if (text.empty()) {
      continue;
    }
    {
      std::optional<FontScope> font;
      Font(tokens, part, font);
      clicked = DrawPart(tokens, part, text, centre_x, y, layout.width) || clicked;
    }
    y += PartHeight(tokens, part, text, layout.width) + tokens.Px(kGap);
  }
  // Claim the space, so the window's scroll range and the next item know about it.
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(avail.x, std::max(avail.y, layout.height)));
  return clicked;
}

}  // namespace dsb::app_ui
